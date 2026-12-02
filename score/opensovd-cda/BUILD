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
load("@rules_python//python:py_binary.bzl", "py_binary")
load("@rules_rust//rust:defs.bzl", "rust_test")
load("//tools/rust_junit:defs.bzl", "rust_junit_test")
load(":needs.bzl", "cda_needs_json")

alias(
    name = "opensovd-cda",
    actual = "@classic-diagnostic-adapter//:opensovd-cda",
)

# Packaging target: the consumer chooses the install location.
pkg_files(
    name = "cda_files",
    srcs = [":opensovd-cda"],
    attributes = pkg_attributes(mode = "0755"),
    strip_prefix = strip_prefix.files_only(),
    visibility = ["//visibility:public"],
)

_INTEGRATION_DATA = [
    "mdd/functional_groups.mdd",
    "mdd/functional_groups.mdd.license",
    "opensovd-cda.sample.toml",
    ":opensovd-cda",
    "//score/examples/sovd-client",
    "//score/opensovd-core:opensovd-gateway",
    "@classic-diagnostic-adapter//testcontainer/odx:mdd",
]

# Runfiles path of the CDA binary. Its first component is the CDA repository's directory, whose
# canonical name depends on how this module fetches the CDA and whether it is root.
_INTEGRATION_ENV = {"CDA_BINARY": "$(rlocationpath :opensovd-cda)"}

_INTEGRATION_DEPS = [
    "@opensovd_core//:http",
    "@opensovd_core//:opensovd-client",
    "@opensovd_core//:serde_json",
    "@opensovd_core//:tokio",
    "@opensovd_core//:tower",
]

rust_test(
    name = "integration_test_binary",
    srcs = ["tests/integration.rs"],
    env = _INTEGRATION_ENV,
    data = _INTEGRATION_DATA,
    tags = ["manual"],
    deps = _INTEGRATION_DEPS,
)

# Only the explicitly provisioned simulator fixture enables diagnostic bus tests.
rust_test(
    name = "simulator_test_binary",
    srcs = ["tests/integration.rs"],
    env = _INTEGRATION_ENV,
    crate_features = ["ecu_simulator"],
    data = _INTEGRATION_DATA,
    tags = ["manual"],
    deps = _INTEGRATION_DEPS,
)

# The ECU databases (MDD) of the CDA's ECU simulator, for an image that runs the CDA against it.
# They are test data, not the databases of a vehicle.
pkg_files(
    name = "cda_test_databases_files",
    srcs = ["@classic-diagnostic-adapter//testcontainer/odx:mdd"],
    attributes = pkg_attributes(mode = "0644"),
    strip_prefix = strip_prefix.files_only(),
    visibility = ["//visibility:public"],
)

# The settings of the ECUs of the CDA's ECU simulator that its integration tests make; some of the
# ECUs need them (protocol, logical gateway address). A consumer appends it to its own configuration.
exports_files(
    ["cda-ecu-sim.toml"],
    visibility = ["//visibility:public"],
)

rust_junit_test(
    name = "integration_test",
    test = ":integration_test_binary",
    sources = ["tests/integration.rs"],
    data = _INTEGRATION_DATA,
    env = _INTEGRATION_ENV,
)

# Runs only with the simulator that tests/ecu_sim_ci.sh provisions, which also runs this target.
rust_junit_test(
    name = "simulator_test",
    test = ":simulator_test_binary",
    sources = ["tests/integration.rs"],
    data = _INTEGRATION_DATA,
    env = _INTEGRATION_ENV,
    tags = ["manual"],
)

py_binary(
    name = "cda_needs",
    srcs = ["cda_needs.py"],
    deps = [
        "@module_template_docs_hub_env//sphinx",
        "@module_template_docs_hub_env//sphinx_needs",
    ],
)

# CDA requirements at the pinned commit, for this module and downstream docs.
cda_needs_json(
    name = "needs_json",
    srcs = ["@classic-diagnostic-adapter//:requirements_docs"],
    project_url = "https://eclipse-opensovd.github.io/classic-diagnostic-adapter",
    visibility = ["//visibility:public"],
)
