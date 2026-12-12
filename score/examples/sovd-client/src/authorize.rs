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
use bytes::Bytes;
use http::{Method, Request, Uri};
use http_body_util::{BodyExt, Full, Limited};
use hyper_util::{client::legacy::Client, rt::TokioExecutor};
use std::{error::Error, io, time::Duration};

/// Obtain a bearer token from an OpenSOVD authorize endpoint.
pub async fn fetch_token(
    url: &str,
    client_id: &str,
    secret: &str,
) -> Result<String, Box<dyn Error>> {
    let base: Uri = url.parse()?;
    if base.scheme_str() != Some("http") || base.authority().is_none() || base.query().is_some() {
        return Err(io::Error::new(io::ErrorKind::InvalidInput, "invalid HTTP base URI").into());
    }
    if !matches!(
        base.host(),
        Some("127.0.0.1" | "localhost" | "[::1]" | "::1")
    ) {
        return Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "credentials require a loopback endpoint",
        )
        .into());
    }
    let uri: Uri = format!("{}/authorize", url.trim_end_matches('/')).parse()?;
    let body = serde_json::to_vec(&serde_json::json!({
        "client_id": client_id,
        "client_secret": secret,
    }))?;
    let request = Request::builder()
        .method(Method::POST)
        .uri(uri)
        .header(http::header::CONTENT_TYPE, "application/json")
        .body(Full::new(Bytes::from(body)))?;
    let client = Client::builder(TokioExecutor::new()).build_http();
    let response = tokio::time::timeout(Duration::from_secs(5), client.request(request)).await??;
    if !response.status().is_success() {
        return Err(io::Error::other("authorization failed").into());
    }
    let bytes = tokio::time::timeout(
        Duration::from_secs(5),
        Limited::new(response.into_body(), 65536).collect(),
    )
    .await?
    .map_err(|_| io::Error::other("invalid authorization response"))?
    .to_bytes();
    let value: serde_json::Value = serde_json::from_slice(&bytes)?;
    if value.get("token_type").and_then(|v| v.as_str()) != Some("Bearer") {
        return Err(io::Error::other("invalid token type").into());
    }
    let token = value
        .get("access_token")
        .and_then(|v| v.as_str())
        .filter(|v| !v.is_empty())
        .ok_or_else(|| io::Error::other("missing access token"))?;
    Ok(token.to_owned())
}
