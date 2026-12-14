# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************

load("@rules_pkg//pkg:mappings.bzl", "pkg_attributes", "pkg_files", "strip_prefix")
load("@rules_rust//rust:defs.bzl", "rust_binary", "rust_library", "rust_test")

rust_library(
    name = "authorization",
    srcs = ["src/authorize.rs"],
    crate_name = "score_authorization",
    edition = "2021",
    visibility = ["//score/opensovd-cda:__pkg__"],
    deps = [
        "@opensovd_core//:bytes",
        "@opensovd_core//:http",
        "@opensovd_core//:http-body-util",
        "@opensovd_core//:hyper-util",
        "@opensovd_core//:serde_json",
        "@opensovd_core//:tokio",
    ],
)

rust_binary(
    name = "sovd-client",
    srcs = ["src/main.rs"],
    edition = "2021",
    visibility = ["//score/opensovd-cda:__pkg__"],
    deps = [
        ":authorization",
        "@opensovd_core//:http",
        "@opensovd_core//:opensovd-client",
        "@opensovd_core//:tokio",
        "@opensovd_core//:tower",
        # Core's crate index, unlike score_crate_index, generates these for QNX as well.
        "@opensovd_core//:tracing",
        "@opensovd_core//:tracing-subscriber",
    ],
)

# Packaging target: the consumer chooses the install location.
pkg_files(
    name = "sovd_client_files",
    srcs = [":sovd-client"],
    attributes = pkg_attributes(mode = "0755"),
    strip_prefix = strip_prefix.files_only(),
    visibility = ["//visibility:public"],
)

rust_test(
    name = "client_test",
    crate = ":sovd-client",
    deps = [
        "@opensovd_core//:opensovd-core",
        "@opensovd_core//:opensovd-server",
    ],
)

rust_test(
    name = "integration_test",
    srcs = ["tests/integration.rs"],
    edition = "2021",
    deps = [
        "@opensovd_core//:opensovd-client",
        "@opensovd_core//:opensovd-core",
        "@opensovd_core//:opensovd-models",
        "@opensovd_core//:opensovd-providers",
        "@opensovd_core//:opensovd-server",
        "@opensovd_core//:tokio",
    ],
)
