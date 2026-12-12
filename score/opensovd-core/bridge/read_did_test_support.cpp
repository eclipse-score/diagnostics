/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
#include "score/opensovd-core/bridge/read_did.h"

namespace
{
class FixtureReader final : public score::mw::diag::uds::ReadDataByIdentifier
{
  public:
    explicit FixtureReader(std::uint8_t fixture) : fixture_{fixture} {}

    score::mw::diag::Future<score::mw::diag::uds::Result<score::mw::diag::ByteVector>> Read(
        const score::mw::diag::uds::MetaData&,
        score::cpp::stop_token) override
    {
        using score::mw::diag::ByteVector;
        using score::mw::diag::uds::Result;
        ByteVector value = fixture_ == 0U ? ByteVector{std::byte{0xff}}
                                          : ByteVector{std::byte{0x22},
                                                       std::byte{0x5c},
                                                       std::byte{0x0a},
                                                       std::byte{0x00},
                                                       std::byte{0xc3},
                                                       std::byte{0xa9}};
        return score::mw::diag::WrapAsFuture(Result<ByteVector>{std::move(value)});
    }

  private:
    std::uint8_t fixture_;
};
}  // namespace

extern "C" opensovd_status score_diag_register_fixture(opensovd_registry* registry, std::uint8_t fixture) noexcept
{
    try
    {
        ::opensovd::ReaderOptions options;
        options.entity = "score-diagnostics";
        options.id = "application.version";
        options.name = "Application Version";
        options.category = "identData";
        options.timeout_ms = 2000U;
        return score::opensovd::bridge::RegisterReadDataByIdentifier(
            registry, options, std::make_shared<FixtureReader>(fixture));
    }
    // Test registration is a C ABI boundary.
    catch (...)
    {
        return OPENSOVD_INVALID_ARGUMENT;
    }
}
