..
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

Release Notes
=============

The release notes list the changes of each tagged version of the Diagnostics module, taken from the commit history.

v0.1.0 (2026-11-10)
-------------------

- chore(github-actions): bump eclipse-score/cicd-workflows/.github/workflows/_docs-cleanup.yml (#54)
- Gateway cda int (#6)
- chore(ci): use Ubuntu 24.04 GitHub Actions runners (#49)
- chore(bazel): keep the declared version at 8.8.2 or newer (#51)
- chore(github-actions): bump the github-actions group with 2 updates (#41)
- chore(bazel): align development-only dependencies (#32)
- chore(docs): update score_docs_as_code gitignore configuration (#20)
- chore(github-actions): bump the github-actions group across 1 directory with 5 updates (#37)
- chore(ci): pin cicd-workflows reference (#35)
- chore(ci): pin cicd-workflows references (#34)
- score/mw/diag: Add DTC C++ API for diag_lib (#26)
- chore(github-actions): bump the github-actions group across 1 directory with 6 updates (#28)
- score/mw/diag: add missing lvalue-ref qualifier to assignment operators (#25)
- score/mw/diag/uds: add special member functions to interface classes (#24)
- build: fix missing entries in ``.gitignore`` (#23)
- score/mw/diag: Add C++ API for DID & RoutineControl (#4)
- enable clang-format checker CI job (#18)
- format issue fixed for rust & .cpp file (#19)
- Rust copyright headers style correction (#15)
- Add ``score_baselibs`` bazel dependency (#14)
- Implementation of initial Rust API Design for diag-lib (#2)
- build: adopt score GCC/Ferrocene toolchains and refresh module lock (#9)
- Comment out default owners in CODEOWNERS (#11)
- build: adopt baselibs-style toolchain settings (#5)
- enforce lockfile consistency (#3)
- Initial Rust API design for diag-lib (#1)

v0.2.0 (2026-11-25)
-------------------

- test(cda): exercise simulated ECU through gateway (#97)
- fix comments from https://github.com/eclipse-score/diagnostics/issues/83 (#85)
- chore(deps): update dependency score_devcontainer to v1.14.0 (#90)
- feat(example): get the client token from authorize (#86)
- feat(gateway): authenticate requests before forwarding (#79)
- feat(bazel): make score_diagnostics consumable from other Bazel modules (#70)
- V1.0 scope (#42)
- chore(pre-commit): bump the pre-commit group across 1 directory with 2 updates (#30)
- chore(github-actions): bump eclipse-score/cicd-workflows/.github/workflows/_docs-cleanup.yml (#71)

v0.3.0 (2026-12-02)
-------------------

- chore(deps): update dependency score_devcontainer to v1.15.0 (#108)
- chore(deps): update dependency score_baselibs to v0.2.21 (#105)
- docs: apply review follow-ups for fault_lib, fault_manager and uds_data_bridge requirements (#103)
- style: apply bazel mod tidy and end-of-file fixes
- test(bazel): repeat the rules_rust override in the consumer test
- build: refresh MODULE.bazel.lock
- build(deps): pin CDA, mbedtls-rs and Core to merged commits
- build(bazel): use reference_integration's rules_rust
- build(example): package the example client for other modules
- feat(example): add a list-apps command to the example client
- docs: describe the pinned upstream commits
- build(deps): pin OpenSOVD Core with the QNX platform settings
- build(deps): pin CDA with the requirements export
- chore(deps): update dependency score_platform to v0.7.8 (#109)
- chore(deps): update dependency score_docs_as_code to v9.2.0 (#110)
- chore(deps): update dependency score_bazel_cpp_toolchains to v1.1.0 (#101)
- chore(deps): update dependency score_platform to v0.7.7 (#100)
- fix(bazel): expose CDA requirements to downstream docs (#99)

v0.4.0 (2026-12-02)
-------------------

- build(deps): fetch Core, CDA and mbedtls-rs as source archives (#113)
