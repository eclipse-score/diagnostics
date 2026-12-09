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

Diagnostics
===========

This documentation describes the structure, usage and configuration of the Diagnostics module. The module implements diagnostic functionalities for the system.

.. contents:: Table of Contents
   :depth: 2
   :local:

Overview
--------

This repository provides the S-CORE Diagnostics module: the SOVD gateway, the classic diagnostic adapter integration,
the UDS data bridge, and the fault library and fault manager.
It uses **C++** and **Rust** with **Bazel** as its build system, and integrates build, test, CI/CD and documentation
tooling from S-CORE.

Project Layout
--------------

The module includes the following top-level structure:

- `score/`: Components of the module (`opensovd-core`, `opensovd-cda`, `mw/diag`)
- `tests/`: Module-level tests
- `examples/`: Usage examples
- `docs/`: Documentation using `docs-as-code` (Sphinx)
- `.github/workflows/`: CI/CD pipelines

.. _diagnostics-quick-start-building-testing:

Quick Start - Building and Testing
----------------------------------

To build the entire module:

.. code-block:: bash

   bazel build --config=score_diag_x86_64_linux //examples/... //tests/... //score/...

To run all tests:

.. code-block:: bash

   bazel test --config=score_diag_x86_64_linux //examples/... //tests/... //score/...

Module Build Configuration
--------------------------

The ``project_config.bzl`` file at the root of the module defines metadata used by Bazel macros.
This file controls build behavior and project-specific settings. It should follow the S-CORE definition.
See `S-CORE user guide for project_config.bzl <https://eclipse-score.github.io/score/main/users_guide/building_simple_application/first_score_module.html#project-config-bzl>`_ for details.

The current configuration is:

.. code-block:: python

   PROJECT_CONFIG = {
       "asil_level": "QM",
       "source_code": ["cpp", "rust"],
   }

The configuration enables conditional build behavior:

* **Language-specific tools**: For C++ code, tools like ``clang-tidy`` are used; for Rust code, ``clippy`` is used
* **Safety level**: The ASIL level affects safety-related build settings and validation
* **Source code languages**: The build system optimizes for the configured languages

Module
------

.. toctree::
   :maxdepth: 1

   module/index
   module/platform_integration

Components
----------

.. toctree::
   :maxdepth: 1

   components/sovd_gateway/index
   components/uds_data_bridge/index
   components/cda/index
   components/fault_lib/index
   components/fault_manager/index

Release Notes
-------------

.. toctree::
   :maxdepth: 1

   release_notes/index
