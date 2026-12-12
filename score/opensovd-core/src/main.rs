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

//! Minimal loopback host for the Core data reader binding.

use opensovd_core::{App, Component, Topology};
use opensovd_ffi::{OpensovdRegistry, Registry};
use opensovd_models::data::DataCategory;
use opensovd_providers::data::{Constant, DataProviderBuilder};
use opensovd_server::Server;
use std::error::Error;
use tokio::net::TcpListener;

unsafe extern "C" {
    fn score_diag_register_demo(registry: *mut OpensovdRegistry, nrc: u8) -> u8;
}

// Core lacks the gateway library; re-enable these tests before leaving draft.
#[cfg(any())]
mod legacy_gateway_tests;

// # req-Id: comp_req__sovd_gateway__hosted_entities
async fn topology(nrc: u8) -> Result<Topology, Box<dyn Error>> {
    let mut readers = Registry::new();
    // SAFETY: the registry is lent only for this call and remains on this thread.
    if unsafe { score_diag_register_demo(readers.as_ffi(), nrc) } != 0 {
        return Err("failed to register the demonstration reader".into());
    }
    topology_with_readers(readers).await
}

async fn topology_with_readers(mut readers: Registry) -> Result<Topology, Box<dyn Error>> {
    let provider = DataProviderBuilder::new()
        .read_data(
            "demo.version",
            "Demo Version",
            &DataCategory::IdentData,
            Constant::new("1.0.0")?,
        )
        .read_data(
            "demo.status",
            "Demo Status",
            &DataCategory::CurrentData,
            Constant::new("ready")?,
        )
        .build()?;
    let app_provider = readers
        .drain_into("score-diagnostics", DataProviderBuilder::new())
        .build()?;
    let topology = Topology::new();
    {
        let mut registry = topology.write().await;
        registry
            .add_component(Component::new("score-demo", "SCORE Demo").with_data_provider(provider));
        registry.add_app(
            App::new("score-diagnostics", "SCORE Diagnostics")
                .with_component_id("score-demo")
                .with_data_provider(app_provider),
        );
    }
    Ok(topology)
}

#[tokio::main(flavor = "current_thread")]
async fn main() -> Result<(), Box<dyn Error>> {
    let listener = TcpListener::bind("127.0.0.1:7690").await?;
    let server = Server::builder()
        .base_uri("http://127.0.0.1:7690/sovd")?
        .listener(listener)
        .topology(topology(0).await?)
        .build()?;
    server.serve().await?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use opensovd_client::Client;
    use std::time::Duration;

    unsafe extern "C" {
        fn score_diag_register_fixture(registry: *mut OpensovdRegistry, fixture: u8) -> u8;
    }

    async fn serve(nrc: u8) -> (tokio::task::JoinHandle<()>, Client) {
        serve_topology(topology(nrc).await.expect("topology")).await
    }

    async fn serve_fixture(fixture: u8) -> (tokio::task::JoinHandle<()>, Client) {
        let mut readers = Registry::new();
        // SAFETY: the registry is borrowed only for this call.
        assert_eq!(
            unsafe { score_diag_register_fixture(readers.as_ffi(), fixture) },
            0
        );
        serve_topology(topology_with_readers(readers).await.expect("topology")).await
    }

    async fn serve_topology(topology: Topology) -> (tokio::task::JoinHandle<()>, Client) {
        let listener = TcpListener::bind("127.0.0.1:0").await.expect("listener");
        let addr = listener.local_addr().expect("address");
        let url = format!("http://{addr}/sovd");
        let server = Server::builder()
            .base_uri(&url)
            .expect("base URI")
            .listener(listener)
            .topology(topology)
            .build()
            .expect("server");
        let task = tokio::spawn(async move {
            server.serve().await.expect("serve");
        });
        let client = Client::builder()
            .base_uri(&format!("{url}/v1"))
            .expect("client URL")
            .timeout(Duration::from_secs(5))
            .build()
            .expect("client");
        (task, client)
    }

    // # verifies: comp_req__uds_data_bridge__read_handlers, comp_req__uds_data_bridge__utf8_data, comp_req__sovd_gateway__hosted_entities
    #[tokio::test(flavor = "current_thread")]
    async fn registered_application_is_discoverable_and_serves_data() {
        let (task, client) = serve(0).await;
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
    }

    // # verifies: comp_req__uds_data_bridge__nrc_errors
    #[tokio::test(flavor = "current_thread")]
    async fn request_out_of_range_is_http_not_found() {
        let (task, client) = serve(0x31).await;
        let error = client
            .app("score-diagnostics")
            .data("application.version")
            .read()
            .send()
            .await
            .expect_err("NRC 0x31");
        assert!(
            matches!(error, opensovd_client::Error::ApiError { status, .. } if status.as_u16() == 404)
        );
        task.abort();
    }

    // # verifies: comp_req__uds_data_bridge__utf8_data
    #[tokio::test(flavor = "current_thread")]
    async fn escaped_utf8_round_trips_through_http() {
        let (task, client) = serve_fixture(1).await;
        let value = client
            .app("score-diagnostics")
            .data("application.version")
            .read()
            .send()
            .await
            .expect("read value");
        assert_eq!(value.data["value"].as_str(), Some("\"\\\n\0\u{e9}"));
        task.abort();
    }

    // # verifies: comp_req__uds_data_bridge__utf8_data
    #[tokio::test(flavor = "current_thread")]
    async fn invalid_utf8_is_an_internal_error() {
        let (task, client) = serve_fixture(0).await;
        let error = client
            .app("score-diagnostics")
            .data("application.version")
            .read()
            .send()
            .await
            .expect_err("invalid UTF-8");
        assert!(
            matches!(error, opensovd_client::Error::ApiError { status, .. } if status.as_u16() == 500)
        );
        task.abort();
    }
}
