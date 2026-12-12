<!--
*******************************************************************************
Copyright (c) 2026 Contributors to the Eclipse Foundation

See the NOTICE file(s) distributed with this work for additional
information regarding copyright ownership.

This program and the accompanying materials are made available under the
terms of the Apache License Version 2.0 which is available at
https://www.apache.org/licenses/LICENSE-2.0

SPDX-License-Identifier: Apache-2.0
*******************************************************************************
-->

# S-CORE Diagnostics Module

This repository contains the **S-CORE Diagnostics** module: the SOVD gateway, the classic diagnostic
adapter integration, and the UDS data bridge. The fault library and fault manager are specified but not
implemented here. It uses **C++** and **Rust** with **Bazel** as its build system, and provides:

- **Build configuration** with Bazel.
- **Testing** (unit and integration tests).
- **Documentation** built with Sphinx (docs-as-code).
- **CI/CD workflows**.
- **Development environment** configuration.

---

## 📂 Project Structure

| File/Folder                         | Description                                       |
| ----------------------------------- | ------------------------------------------------- |
| `README.md`                         | Short description & build instructions            |
| `score/`                            | Components of the module                          |
| `tests/`                            | Module-level tests                                |
| `examples/`                         | Example files used for guidance                   |
| `docs/`                             | Documentation (Sphinx, docs-as-code)              |
| `.github/workflows/`                | CI/CD pipelines                                   |
| `.bazelrc`, `MODULE.bazel`, `BUILD` | Bazel configuration & settings                    |
| `project_config.bzl`                | Project-specific metadata for Bazel macros        |
| `LICENSE`                           | Licensing information                             |
| `CONTRIBUTION.md`                   | Contribution guidelines                           |

---

## 🚀 Getting Started

### 1️⃣ Clone the Repository

```sh
git clone https://github.com/eclipse-score/diagnostics.git
cd diagnostics
```

### 2️⃣ Build the Module

To build the module and its examples, the following command can be used:

```sh
bazel build --config=score_diag_x86_64_linux //examples/... //tests/... //score/...
```

The `score_diag_x86_64_linux` configuration is described in
[Toolchain Architecture](#-toolchain-architecture).

### 3️⃣ Run Tests

```sh
bazel test --config=score_diag_x86_64_linux //examples/... //tests/... //score/...
```

---

## 🛠 Tools & Linters

The template integrates **tools and linters** from **centralized repositories** to ensure consistency across projects.

- **C++:** `clang-tidy`, `cppcheck`, `Google Test`
- **Rust:** `clippy`, `rustfmt`, `Rust Unit Tests`
- **CI/CD:** GitHub Actions for automated builds and tests

### CodeQL Findings

Assess production alerts separately from tests and mocks. The selected CodeQL
checks provide automated findings for review; this C++ scan does not analyze Rust
or establish safety across the C ABI.

For reusable analysis configuration and tooling, see the communication project's
[static-analysis setup](https://github.com/eclipse-score/communication/tree/main/quality/static_analysis).

The following remaining patterns need review rather than blanket suppression.
These are triage rationales, not approved exceptions:

| Check | Scope and Rationale |
|-------|---------------------|
| Global namespace declarations | The bridge's opaque types and callback typedefs form a C-compatible interface. C++ namespaces cannot replace those C declarations without redesigning the interface. |
| Use of `reinterpret_cast` | The bridge lends the byte buffer to a callback without copying. A compile-time assertion requires `uint8_t` to be `unsigned char`, which may inspect object representations. The callback must not retain the pointer; Rust copies the bytes before returning. |
| Smart-pointer factory functions | The bridge adopts handles using custom deleters that call the C release functions. `make_unique` does not construct these custom-deleter pointer types or adopt existing C handles. |
| Hidden inherited virtual functions | The `Simple*` UDS adapters deliberately expose synchronous overloads and privately finalize the cancellation-aware overloads. The existing tests exercise dispatch through the full base interfaces; renaming the synchronous methods would change the implementer API. |
| Implicit boolean conversions | The validator precondition and future-result check are reported as conversions from `unknown`. Treat these as analysis limitations pending manual type review, not demonstrated non-boolean conditions. |

GoogleTest/GoogleMock expansions also produce alerts at test call sites, including
generated branches, boolean conversions, linkage and mock exception paths. Keep
those findings visible in the test report, but do not modify vendored framework
code or weaken production interfaces merely to reduce their count. Intentional
contract-test temporaries and the bridge's callback-context cast also require
test-specific review. Alert counts are not counts of confirmed defects.

---

## 📖 Documentation

- The documentation is in `docs/` and is built with Sphinx (docs-as-code):

```sh
bazel build //:docs
```

---

## ⚙️ `project_config.bzl`

This file defines project-specific metadata used by Bazel macros, such as `dash_license_checker`.

### 📌 Purpose

It provides structured configuration that helps determine behavior such as:

- Source language type (used to determine license check file format)
- Safety level or other compliance info (e.g. ASIL level)

### 📄 Example Content

```python
PROJECT_CONFIG = {
    "asil_level": "QM",  # or "ASIL-A", "ASIL-B", etc.
    "source_code": ["cpp", "rust"]  # Languages used in the module
}
```

### 🔧 Use Case

When used with macros like `dash_license_checker`, it allows dynamic selection of file types
 (e.g., `cargo`, `requirements`) based on the languages declared in `source_code`.

---

## 🔧 Toolchain Architecture

The Core binding draft replaces the S-CORE gateway with a loopback-only demonstration host.
Federation, CDA forwarding, authentication, TLS, CORS, mDNS and configurable gateway options are
not available. The reference-integration showcase requires the former gateway and does not work
with this host. See [the host README](score/opensovd-core/README.md).

The OpenSOVD gateway, CDA and client are development prototypes. The gateway
target is public, `//score/opensovd-core:gateway_files` and
`//score/opensovd-cda:cda_files` package the gateway and the CDA for an image,
and `opensovd_core`, `classic-diagnostic-adapter` and `mbedtls-rs` are source
archives that this module fetches itself, so another Bazel module can build them
by depending on `score_diagnostics` alone.
`//score/examples/sovd-client:sovd_client_files` packages the example client,
for example for a health check on an image: `sovd-client list-apps [URL]`
prints the id of each app of the server on its own line and exits
with a non-zero status on any error. The URL defaults to `SOVD_BASE_URL`, then
to `http://127.0.0.1:7690/sovd/v1`; `SOVD_CLIENT_ID` and `SOVD_CLIENT_SECRET`
set the credentials for an authenticated gateway on loopback; without them the
client makes unauthenticated requests. The client logs to stderr.

The three are fetched with `http_archive`, not as Bazel modules, so a consumer
does not declare or override them and does not see them: it uses the targets
and aliases of `score_diagnostics`. Their own `MODULE.bazel` is not evaluated,
so [MODULE.bazel](MODULE.bazel) repeats the crate universes they declare, with
lockfiles in [bazel/crates](bazel/crates). Keep both in sync when bumping a pin
and repin with `CARGO_BAZEL_REPIN=true bazel mod deps`. The crate universe of
CDA's optional CAN transport is left out; only `sd-notify`, which CDA's Linux
build takes from it, is provided.

Bazel only honours `single_version_override` in the root module. A consumer of
`score_diagnostics` must therefore repeat its `rules_rust`
`single_version_override` (see [MODULE.bazel](MODULE.bazel)). Override patches
must be files of the root module, so the consumer also carries its own copy of
[patches/rules_rust](patches/rules_rust). reference_integration already uses the
same `rules_rust` with these patches.

The archives pin upstream commits that are not released yet:

- `classic-diagnostic-adapter`: a commit on `main` that contains
  [CDA PR #779](https://github.com/eclipse-opensovd/classic-diagnostic-adapter/pull/779),
  the `requirements_docs` export from
  [CDA PR #763](https://github.com/eclipse-opensovd/classic-diagnostic-adapter/pull/763)
  and the crate-universe lockfiles from
  [CDA PR #776](https://github.com/eclipse-opensovd/classic-diagnostic-adapter/pull/776).
- `mbedtls-rs`: a commit on `main`, at least the one CDA pins.
- `opensovd_core`: the Core binding draft
  [OpenSOVD PR #348](https://github.com/eclipse-opensovd/opensovd-core/pull/348), including the
  Bazel module prerequisites from [PR #347](https://github.com/eclipse-opensovd/opensovd-core/pull/347).

All Linux targets, including the OpenSOVD gateway, CDA and example client, use
the `score_diag_x86_64_linux` configuration. Host build tools and target code
use the same hermetic toolchains:

| Component | Toolchain | Version |
|-----------|-----------|---------|
| **C/C++** | GCC (hermetic) | 12.2.0 |
| **Rust** | Ferrocene | Pinned by `score_toolchains_rust` 0.10.1 |

`rules_foreign_cc` 0.17.0 uses pkgconf for native dependency builds with the
hermetic GCC toolchain. Auto-detected system C/C++ toolchains are disabled.
Using the Ferrocene toolchain does not itself qualify the application code.

QNX is not supported by the pinned Core revision in this draft. The QNX-specific
crate patches and platform settings were supplied by `feat/score-integration`;
they are not included here.

Strict C/C++ warnings are enabled. Warnings are errors for this repository's
sources in both target and host builds; external dependencies and vendored C
compiled by Rust build scripts retain nonfatal warnings.

### Configuration

Toolchains are registered in [MODULE.bazel](MODULE.bazel), and platform and
warning settings are defined in [.bazelrc](.bazelrc).

```sh
bazel build --config=score_diag_x86_64_linux //examples/... //tests/... //score/...
bazel test --config=score_diag_x86_64_linux //examples/... //tests/... //score/...
```

### ECU simulator test data

`//score/opensovd-cda:cda_test_databases_files` packages all ECU databases (MDD) of the ECU
simulator of the classic diagnostic adapter (CDA). Some of its ECUs only work with the settings
that the integration tests of the CDA make for them (`ignore_protocol`, the logical gateway
addresses, com-params): `score/opensovd-cda/cda-ecu-sim.toml` has exactly those and nothing else.
A consumer appends it to its own CDA configuration, which sets the paths, address and port.

The `On PR` workflow also runs `score/opensovd-cda/tests/ecu_sim_ci.sh`. It starts the `ecu-sim`
service of the pinned CDA's `testcontainer/docker-compose.yml` and runs
`//score/opensovd-cda:simulator_test`, whose JUnit report reaches the documentation's
`test-reports`. The test seeds a fault through the simulator's control API, checks a live VIN,
faults with snapshot and extended data, clear, routine lifecycle and hard reset through the gateway,
and finally checks the diagnostic requests the simulator recorded and its final state, so an empty
run cannot pass and any failure is in the report. The Core client performs GET and PUT requests; a
test-only `curl` helper performs POST and DELETE, which the pinned client does not expose. It needs
Linux, Docker Compose, `curl` and `iproute2`. It is meant for a throwaway CI runner: like upstream,
the simulator runs privileged on the fixed network `172.42.0.0/16` and publishes its control port
8181 on the host. The regular Bazel tests remain bus-free: only the manual `simulator_test_binary`
target enables the `ecu_simulator` Rust feature.

Seeding through the simulator control API is fixture setup, not an SOVD operation.
The pinned CDA reports an execution as `completed` after each positive RequestResults response,
even while the TimeCircuits result still reports less than 100% progress; the test checks both.
