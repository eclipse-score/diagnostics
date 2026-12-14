// *******************************************************************************
// Copyright (c) 2026 Contributors to the Eclipse Foundation
//
// See the NOTICE file(s) distributed with this work for additional
// information regarding copyright ownership.
//
// This program and the accompanying materials are made available under the
// terms of the Apache License Version 2.0 which is available at
// <https://www.apache.org/licenses/LICENSE-2.0>
//
// SPDX-License-Identifier: Apache-2.0
// *******************************************************************************

    use super::*;
    use opensovd_client::Client;

    // # verifies: comp_req__sovd_gateway__upstream_config
    #[test]
    fn upstream_configuration_accepts_mixed_urls_and_rejects_invalid_urls() {
        let parse = |urls| {
            opensovd_gateway::cli::try_parse_from(["opensovd-gateway", "--upstream-url", urls])
                .expect("options")
                .upstream
                .config()
        };
        let config = parse("http://localhost:20002/vehicle/v15,unix:///run/cda.sock:/vehicle/v15")
            .expect("mixed upstreams");
        assert_eq!(config.upstreams.len(), 2);
        assert!(parse("https://localhost:20002/vehicle/v15").is_err());
        assert!(parse("unix:relative.sock").is_err());
    }

    fn spawn_gateway(
        options: opensovd_gateway::cli::Cli,
        topology: Topology,
    ) -> tokio::task::JoinHandle<Result<(), String>> {
        tokio::spawn(async move {
            opensovd_gateway::run_with_shutdown(options, topology, std::future::pending())
                .await
                .map_err(|error| format!("{error:#}"))
        })
    }

    /// The gateway binds its own port from the URL, so a free port is picked and released before it
    /// starts. Another process can take it in between; the gateway then exits during startup and is
    /// retried on a new port.
    const START_ATTEMPTS: usize = 5;

    fn free_address() -> std::net::SocketAddr {
        std::net::TcpListener::bind("127.0.0.1:0")
            .and_then(|listener| listener.local_addr())
            .expect("pick test port")
    }

    async fn wait_for_ready(
        task: &mut tokio::task::JoinHandle<Result<(), String>>,
        client: &Client,
    ) -> Result<(), String> {
        let ready = tokio::time::timeout(Duration::from_secs(5), async {
            loop {
                let request = client.list_apps();
                tokio::select! {
                    result = &mut *task => return Err(format!("gateway exited before readiness: {result:?}")),
                    result = request.send() => if result.is_ok() { return Ok(()); },
                }
                tokio::time::sleep(Duration::from_millis(20)).await;
            }
        }).await;
        match ready {
            Ok(result) => result,
            Err(_) => {
                task.abort();
                Err("gateway did not become ready within 5 seconds".to_owned())
            },
        }
    }

    #[tokio::test(flavor = "current_thread")]
    async fn gateway_startup_errors_are_reported() {
        // Option parsing rejects invalid configurations such as wildcard CORS with credentials, so
        // the startup error is a port that this test holds until the gateway has given up.
        let reservation = std::net::TcpListener::bind("127.0.0.1:0").expect("reserve test port");
        let address = reservation.local_addr().expect("test address");
        let url = format!("http://{address}/sovd");
        let options = opensovd_gateway::cli::try_parse_from(["opensovd-gateway", "--url", url.as_str()])
            .expect("options");
        let mut task = spawn_gateway(options, topology().await.expect("topology"));
        let client = Client::builder()
            .base_uri(&format!("http://{address}/sovd/v1"))
            .expect("URL")
            .build()
            .expect("client");
        let error = wait_for_ready(&mut task, &client).await.expect_err("occupied port");
        drop(reservation);
        assert!(error.contains("failed to bind"), "{error}");
    }

    #[tokio::test(flavor = "current_thread")]
    async fn gateway_shutdown_runners_preserve_startup_errors() {
        for supplied_auth in [false, true] {
            let reservation = std::net::TcpListener::bind("127.0.0.1:0").expect("reserve test port");
            let url = format!("http://{}/sovd", reservation.local_addr().expect("test address"));
            let options = opensovd_gateway::cli::try_parse_from(["opensovd-gateway", "--url", url.as_str()])
                .expect("options");
            let result = tokio::time::timeout(Duration::from_secs(5), async move {
                if supplied_auth {
                    let auth = auth::configured(&options).expect("placeholder auth");
                    opensovd_gateway::run_with_auth_and_shutdown(
                        options,
                        Topology::default(),
                        auth,
                        std::future::pending(),
                    )
                    .await
                } else {
                    opensovd_gateway::run_with_shutdown(options, Topology::default(), std::future::pending()).await
                }
            })
            .await
            .expect("runner must reject an occupied port promptly");
            drop(reservation);
            let error = result.expect_err("occupied port");
            assert!(error.to_string().contains("failed to bind"), "{error}");
        }
    }

    /// Runs the gateway on a free port of the loopback address with the extra `options`, such as
    /// `--upstream-url`, until the returned task is aborted.
    async fn serve(options: &[&str]) -> (tokio::task::JoinHandle<Result<(), String>>, Client) {
        let mut last_error = String::new();
        for _ in 0..START_ATTEMPTS {
            let url = format!("http://{}/sovd", free_address());
            let parsed = opensovd_gateway::cli::try_parse_from(
                ["opensovd-gateway", "--url", url.as_str()]
                    .into_iter()
                    .chain(options.iter().copied()),
            )
            .expect("options");
            let topology = topology().await.expect("topology");
            let mut task = spawn_gateway(parsed, topology);
            let client = Client::builder()
                .base_uri(&format!("{url}/v1"))
                .expect("URL")
                .timeout(Duration::from_secs(5))
                .build()
                .expect("client");
            match wait_for_ready(&mut task, &client).await {
                Ok(()) => return (task, client),
                Err(error) => last_error = error,
            }
        }
        panic!("gateway did not start on any free port: {last_error}");
    }

    // # verifies: comp_req__uds_data_bridge__read_handlers, comp_req__uds_data_bridge__utf8_data, comp_req__sovd_gateway__hosted_entities
    #[tokio::test(flavor = "current_thread")]
    async fn registered_application_is_discoverable_and_serves_data() {
        let (task, client) = serve(&[]).await;
        let apps = client.list_apps().send().await.expect("list apps");
        assert!(apps.items.iter().any(|app| app.id == "score-diagnostics"));
        let app = client.app("score-diagnostics");
        let location = app.located_on().await.expect("app location");
        assert!(location.is_some_and(|component| component.id == "score-demo"));
        let version = app
            .data("application.version")
            .read()
            .send()
            .await
            .expect("app version");
        assert_eq!(version.data["value"].as_str(), Some("1.0.0"));
        task.abort();
        let _ = task.await;
    }

    /// A fake CDA on a Unix domain socket: every request gets one component, with an href to the
    /// CDA's own API, as the CDA sends them.
    fn serve_socket_upstream(path: &std::path::Path) -> tokio::task::JoinHandle<()> {
        use tokio::io::{AsyncReadExt, AsyncWriteExt};
        let listener = tokio::net::UnixListener::bind(path).expect("socket");
        tokio::spawn(async move {
            while let Ok((mut stream, _)) = listener.accept().await {
                tokio::spawn(async move {
                    let mut request = Vec::new();
                    let mut buffer = [0u8; 1024];
                    while !request.windows(4).any(|window| window == b"\r\n\r\n") {
                        match stream.read(&mut buffer).await {
                            Ok(0) | Err(_) => return,
                            Ok(read) => request.extend_from_slice(&buffer[..read]),
                        }
                    }
                    let body = r#"{"items":[{"id":"ecu1","name":"ecu1","href":"http://localhost/Vehicle/v15/components/ecu1"}]}"#;
                    let response = format!(
                        "HTTP/1.1 200 OK\r\ncontent-type: application/json\r\ncontent-length: {}\r\nconnection: close\r\n\r\n{body}",
                        body.len()
                    );
                    let _ = stream.write_all(response.as_bytes()).await;
                });
            }
        })
    }

    // # verifies: comp_req__sovd_gateway__upstream_config
    #[tokio::test(flavor = "current_thread")]
    async fn upstream_entities_are_listed_over_a_unix_socket() {
        let dir = std::env::temp_dir().join(format!("score-gateway-test-{}", std::process::id()));
        std::fs::create_dir_all(&dir).expect("directory");
        let path = dir.join("cda.sock");
        let _ = std::fs::remove_file(&path);
        let cda = serve_socket_upstream(&path);
        let url = format!("unix:{}:/vehicle/v15", path.display());
        let (task, client) = serve(&["--upstream-url", &url]).await;
        let components = client.list_components().send().await.expect("list components");
        let ecu = components.items.iter().find(|component| component.id == "ecu1");
        let ecu = ecu.unwrap_or_else(|| panic!("ecu1 not listed: {components:?}"));
        let href = &ecu.href.0;
        assert!(
            href.starts_with("http://127.0.0.1:") && href.ends_with("/sovd/v1/components/ecu1"),
            "href not rewritten to the gateway: {href}"
        );
        task.abort();
        cda.abort();
        let _ = std::fs::remove_dir_all(&dir);
    }

    // # verifies: comp_req__sovd_gateway__upstream_unavailable
    #[tokio::test(flavor = "current_thread")]
    async fn unreachable_upstream_keeps_local_entities_available() {
        let unused = std::net::TcpListener::bind("127.0.0.1:0").expect("port");
        let url = format!("http://{}/vehicle/v15", unused.local_addr().expect("address"));
        drop(unused);
        let (task, client) = serve(&["--upstream-url", &url]).await;
        let apps = client.list_apps().send().await.expect("list apps");
        assert!(apps.items.iter().any(|app| app.id == "score-diagnostics"));
        let error = client
            .app("sovd2uds")
            .list_data()
            .send()
            .await
            .expect_err("forwarded request");
        assert!(
            matches!(&error, opensovd_client::Error::ApiError { status, .. } if status.as_u16() == 502),
            "{error:?}"
        );
        assert!(
            !format!("{error:?}").contains(&url),
            "upstream address leaked: {error:?}"
        );
        task.abort();
        let _ = task.await;
    }
