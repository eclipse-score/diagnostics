# ReadDataByIdentifier adapter

The Core C ABI and its C++17 binding are provided by opensovd-core. This
directory implements only the S-CORE adapter: register a
`score::mw::diag::uds::ReadDataByIdentifier` handler with
`RegisterReadDataByIdentifier`, passing a Core registry and reader options.
The Rust demonstration host lends its registry to one C registration entry
point; it does not implement a data-reader FFI.

The adapter dispatches the handler on a worker and waits for its future without
blocking the Rust runtime. Dispatch to the same handler is serialized. The
`max_pending` reader option limits active requests across all registrations of
the same handler; it defaults to eight and must agree across those registrations.
Cancellation requests the handler's stop token. A handler must return from `Read` promptly
and honor the token, including when a read is waiting for dispatch.

The returned bytes are encoded as a JSON string inside `{"value": ...}`.
Quotes, backslashes and control characters are escaped; Core checks UTF-8 and
the JSON before completing the read. NRC 0x31 becomes Core's not-found status
and HTTP 404. Other NRCs and invalid UTF-8 produce an internal error.

The host is a loopback-only demonstration, not an authenticated production
gateway. See [the host README](../README.md) for functionality absent from this
draft.
