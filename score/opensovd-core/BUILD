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

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("@rules_pkg//pkg:mappings.bzl", "pkg_attributes", "pkg_files", "strip_prefix")
load("@rules_rust//rust:defs.bzl", "rust_binary", "rust_test")
load("//tools/rust_junit:defs.bzl", "rust_junit_test")

cc_library(
    name = "read_did_bridge",
    srcs = ["bridge/read_did.cpp"],
    hdrs = ["bridge/read_did.h"],
    visibility = ["//visibility:public"],
    deps = [
        "//score/mw/diag/uds",
        "//score/mw/diag/uds:negative_response_code",
        "@opensovd_core//opensovd-ffi:cpp_api",
    ],
)

cc_test(
    name = "read_did_bridge_test",
    srcs = ["bridge/read_did_test.cpp"],
    deps = [
        ":read_did_bridge",
        "@googletest//:gtest_main",
        "@opensovd_core//opensovd-ffi:cpp_api",
    ],
)

cc_library(
    name = "read_did_test_support",
    testonly = True,
    srcs = ["bridge/read_did_test_support.cpp"],
    deps = [":read_did_bridge"],
)

rust_binary(
    name = "opensovd-gateway",
    srcs = [
        "src/legacy_gateway_tests.rs",
        "src/main.rs",
    ],
    crate_name = "score_gateway",
    edition = "2021",
    features = ["link_std_cpp_lib"],
    visibility = ["//visibility:public"],
    deps = [
        ":read_did_bridge",
        "@opensovd_core//:opensovd-core",
        "@opensovd_core//opensovd-ffi:opensovd_ffi",
        "@opensovd_core//:opensovd-models",
        "@opensovd_core//:opensovd-providers",
        "@opensovd_core//:opensovd-server",
        "@opensovd_core//:tokio",
    ],
)

# Packaging target: the consumer chooses the install location.
pkg_files(
    name = "gateway_files",
    srcs = [":opensovd-gateway"],
    attributes = pkg_attributes(mode = "0755"),
    strip_prefix = strip_prefix.files_only(),
    visibility = ["//visibility:public"],
)

rust_test(
    name = "application_registration_test_binary",
    crate = ":opensovd-gateway",
    tags = ["manual"],
    deps = [
        ":read_did_test_support",
        "@opensovd_core//:opensovd-client",
        "@opensovd_core//:serde_json",
    ],
)

rust_junit_test(
    name = "application_registration_test",
    test = ":application_registration_test_binary",
    sources = ["src/main.rs"],
)

rust_test(
    name = "gateway_auth_test",
    srcs = [
        "src/auth.rs",
        "//score/opensovd-core/tests:auth.rs",
    ],
    crate_root = "//score/opensovd-core/tests:auth.rs",
    edition = "2021",
    # Core lacks the gateway library; re-enable this test before leaving draft.
    tags = ["manual"],
    deps = [
        "@opensovd_core//:axum",
        "@opensovd_core//:jsonwebtoken",
        "@opensovd_core//:opensovd-core",
        "@opensovd_core//:opensovd-gateway-lib",
        "@opensovd_core//:opensovd-models",
        "@opensovd_core//:opensovd-server",
        "@opensovd_core//:serde_json",
        "@opensovd_core//:tokio",
    ],
)

# Implementation sources only: test code verifies requirements through the test reports, so a
# `req-Id:` annotation in a test would count as implementation coverage.
filegroup(
    name = "requirement_sources",
    srcs = [
        "bridge/read_did.cpp",
        "src/main.rs",
    ],
    visibility = ["//:__pkg__"],
)
