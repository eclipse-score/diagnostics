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

# S-CORE OpenSOVD demonstration host

`//score/opensovd-core:opensovd-gateway` is a minimal, loopback-only demonstration
host for Core's data reader binding. It serves the `score-demo` component and the
`score-diagnostics` app at `http://127.0.0.1:7690/sovd/v1`. It is not a
production gateway and does not authenticate callers.

The Core revision used for this draft does not include the integration branch's
embeddable gateway. The host therefore does not provide upstream federation or
CDA forwarding, authentication or authorization, TLS, CORS configuration,
mDNS discovery, configurable gateway options, or graceful SIGTERM handling.
The former gateway authentication and federation integration tests cannot run
against this host. Do not expose it to an untrusted network.

The C++ adapter and its ownership and cancellation rules are described in
[bridge/README.md](bridge/README.md). QNX builds of this integration are not
supported by this pin; the QNX crate patches from `feat/score-integration` are
not included.
