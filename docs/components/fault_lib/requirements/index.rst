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

.. _fault_lib_requirements:

Requirements
############

.. document:: Fault Library Requirements
   :id: doc__fault_lib_requirements
   :status: draft
   :version: 1
   :safety: QM
   :security: YES
   :realizes: wp__requirements_comp
   :tags: requirements, fault_lib

Functional Requirements
=======================

.. comp_req:: Component Fault Catalog
   :id: comp_req__fault_lib__catalog
   :reqtype: Interface
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib_catalog
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall provide an API for defining and managing component fault catalogs. It shall accept a
   fault catalog as a strongly typed value, which may be constructed programmatically using
   the provided API. It shall not read a fault catalog from the filesystem and shall not parse it from JSON.
   Passing raw JSON or other untyped representations like strings shall not be allowed, as it moves the parsing and validation responsibility into the fault library.

.. comp_req:: Unique Fault IDs in a Catalog
   :id: comp_req__fault_lib__catalog_unique_ids
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib_catalog
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall refuse a catalog that defines a fault ID twice.

.. comp_req:: Fault Reporting
   :id: comp_req__fault_lib__reporting
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall let a component report a fault of its catalog with its lifecycle stage, the time of
   the report and optional environment data, through a reporter bound once to the fault's descriptor.

.. comp_req:: Framework Agnostic
   :id: comp_req__fault_lib__framework_agnostic
   :reqtype: Non-Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall be usable from synchronous code without an async runtime and from several threads,
   particularly also concurrently at the same point in time.

.. comp_req:: C and C++ Interface
   :id: comp_req__fault_lib__c_cpp_interface
   :reqtype: Interface
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall provide its fault reporting API to C and C++17 components through a versioned C ABI,
   generated from the fault library, and a C++17 binding on top of that C ABI. Both shall be part of the fault
   library, so that a component that reports faults does not need a binding of its own.

.. comp_req:: Debouncing
   :id: comp_req__fault_lib__debounce
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib_debounce
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall debounce reports per fault before relaying them, with a policy configured in the
   fault catalog: a minimum count within a time window, a hold time, and/or an edge with a cooldown.

.. comp_req:: Enabling Conditions
   :id: comp_req__fault_lib__enabling_conditions
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall let a component report the status of an enabling condition and let fault monitors
   query it.

.. comp_req:: Relay to the Fault Manager
   :id: comp_req__fault_lib__relay
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall relay reports to the diagnostic fault manager over IPC. A report whose send fails
   with a transient error (transport down, timeout, queue full or rate limited) shall be kept in a retry queue.
   The retry queue shall hold a configurable number of reports, 512 by default. Each report shall be queued
   separately, so a new report for a fault that already has a queued report is queued as well and is not merged
   with it. The order in which reports of the same fault are sent is defined by :need:`comp_req__fault_lib__relay_order`.

.. comp_req:: Relay Order
   :id: comp_req__fault_lib__relay_order
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_lib_catalog, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault catalog shall configure for each fault whether its reports are relayed ordered or unordered, ordered
   by default. For an ordered fault, the fault library shall send the reports in the order they were reported: a
   new report of a fault that has a report in the retry queue shall be queued behind it and sent only after each
   earlier report of that fault is sent or dropped. For an unordered fault, a new report shall be sent at once and
   queued reports may be sent in any order, so the fault manager may receive reports of that fault in a different
   order than they were reported.

.. comp_req:: Relay Retry Queue Overflow
   :id: comp_req__fault_lib__relay_queue_overflow
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   When the retry queue is full, the fault library shall reject a new report and return an error to the reporting
   component. It shall not drop queued reports to make room. This applies to both ordered and unordered faults.

.. comp_req:: Relay Retries
   :id: comp_req__fault_lib__relay_retry
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   Each report in the retry queue shall be retried a configurable number of times, 10 by default, with the delay
   doubling from 100 ms up to 5 s, and shall be dropped after the last failed attempt.

.. comp_req:: Relay Drop Logging
   :id: comp_req__fault_lib__relay_drop_logging
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall log each report it drops, whether its retries are exhausted or its send fails with an
   error that is not transient.

.. comp_req:: Relay Permanent Errors
   :id: comp_req__fault_lib__relay_permanent_error
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall drop a report at once when its send fails with an error that is not transient.

.. comp_req:: Relay Acknowledgement
   :id: comp_req__fault_lib__relay_success
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib, feat_req__diagnostics__fault_manager
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall count a successful send as relayed and shall not wait for an acknowledgement from the
   fault manager.

.. comp_req:: Reporting Errors
   :id: comp_req__fault_lib__report_errors
   :reqtype: Functional
   :security: NO
   :safety: QM
   :derived_from: feat_req__diagnostics__fault_lib
   :status: invalid
   :version: 1
   :satisfied_by: comp__fault_lib

   The fault library shall return an error to the reporting component when a report cannot be relayed or
   queued.

Assumptions of Use (AoU)
========================

.. aou_req:: Fault IDs
   :id: aou_req__fault_lib__fault_ids
   :reqtype: Non-Functional
   :security: NO
   :safety: QM
   :status: valid
   :version: 1

   The integrator shall give the faults of a component's catalog IDs that are unique within that catalog and
   shall use only ASCII in text fault IDs and environment data.

.. aou_req:: Fault Catalog Loading
   :id: aou_req__fault_lib__catalog_loading
   :reqtype: Non-Functional
   :security: NO
   :safety: QM
   :status: invalid
   :version: 1

   The user of the fault library shall read and parse a stored fault catalog and pass it to the fault library as a
   ``FaultCatalogConfig`` value.

Verification
============

The requirements are verified by the tests of Eclipse OpenSOVD fault-lib at commit ``12dac50``. fault-lib does
not tag its tests with requirement IDs yet, so they are listed here instead of being linked automatically.

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Requirement
     - Tests in fault-lib
   * - :need:`comp_req__fault_lib__catalog`
     - No fault-lib test yet. fault-lib still loads catalogs from JSON files and strings.
   * - :need:`comp_req__fault_lib__catalog_unique_ids`
     - `duplicate_fault_id_returns_error <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/common/src/catalog.rs>`__, `catalog_builder_rejects_duplicate_text_fault_id <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_error_paths.rs>`__
   * - :need:`comp_req__fault_lib__reporting`
     - `publish_success <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__, `report_fault_with_env_data_and_query <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_report_and_query.rs>`__
   * - :need:`comp_req__fault_lib__framework_agnostic`
     - `req1_reporter_requires_no_async_runtime <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__, `req1_reporter_is_send_sync <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__, `concurrent_process_and_query_does_not_panic <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_concurrent_access.rs>`__
   * - :need:`comp_req__fault_lib__c_cpp_interface`
     - No fault-lib test yet. fault-lib has no C ABI or C++ binding at this commit;
       `eclipse-opensovd/fault-lib#13 <https://github.com/eclipse-opensovd/fault-lib/pull/13>`__ adds them.
   * - :need:`comp_req__fault_lib__debounce`
     - `count_with_window_reports_only_after_min_count_within_window <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/common/src/debounce.rs>`__, `holdtime_requires_continuous_duration_before_report <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/common/src/debounce.rs>`__, `edge_with_cooldown_reports_first_then_suppresses_during_cooldown <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/common/src/debounce.rs>`__, `req3_descriptor_supports_reporter_side_debounce <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__
   * - :need:`comp_req__fault_lib__enabling_conditions`
     - `enabling_condition_status_transitions <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_debounce_aging_cycles_ec.rs>`__
   * - :need:`comp_req__fault_lib__relay`
     - `cache_for_retry_adds_to_queue <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__, `handle_send_failure_caches_on_transient_error <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__, `retry_config_defaults_are_sensible <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__
   * - :need:`comp_req__fault_lib__relay_order`
     - No fault-lib test yet. fault-lib relays all faults unordered and has no ordered mode.
   * - :need:`comp_req__fault_lib__relay_queue_overflow`
     - No fault-lib test yet. fault-lib drops the oldest report when the retry queue is full.
   * - :need:`comp_req__fault_lib__relay_retry`
     - `backoff_delay_grows_exponentially <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__, `process_retries_drops_after_max_retries <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__, `retry_config_defaults_are_sensible <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__
   * - :need:`comp_req__fault_lib__relay_drop_logging`
     - No fault-lib test checks the log entries yet.
   * - :need:`comp_req__fault_lib__relay_permanent_error`
     - `handle_send_failure_drops_on_permanent_error <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__, `permanent_errors_classified_correctly <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__
   * - :need:`comp_req__fault_lib__relay_success`
     - `process_retries_succeeds_on_first_retry <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/ipc_worker.rs>`__ (checks removal from the queue on success; no test covers the missing acknowledgement wait)
   * - :need:`comp_req__fault_lib__report_errors`
     - `req2_sink_error_propagates_to_caller <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__, `publish_fail <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/src/fault_lib/src/reporter.rs>`__
   * - :need:`aou_req__fault_lib__fault_ids`
     - `unicode_in_text_fault_id_rejected <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_boundary_values.rs>`__, `unicode_in_env_data_rejected <https://github.com/eclipse-opensovd/fault-lib/blob/12dac502616701734f90a61edca1326ae2ac6506/tests/integration/src/test_boundary_values.rs>`__
