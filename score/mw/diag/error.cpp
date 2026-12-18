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

/// @file error.cpp
/// @brief Implement the builder error domain.

#include "score/mw/diag/error.h"

namespace score::mw::diag
{

namespace
{

constexpr BuilderErrorDomain kErrorDomain{};

}  // namespace

BuilderErrorCode ToBuilderErrorCode(const score::result::ErrorCode& code) noexcept
{
    switch (code)
    {
        case static_cast<score::result::ErrorCode>(BuilderErrorCode::kServiceAlreadyOffered):
            return BuilderErrorCode::kServiceAlreadyOffered;
        case static_cast<score::result::ErrorCode>(BuilderErrorCode::kServiceConfigurationMismatch):
            return BuilderErrorCode::kServiceConfigurationMismatch;
        case static_cast<score::result::ErrorCode>(BuilderErrorCode::kServiceDebouncingConfigurationInconsistent):
            return BuilderErrorCode::kServiceDebouncingConfigurationInconsistent;
        case static_cast<score::result::ErrorCode>(BuilderErrorCode::kInvalidArgument):
            return BuilderErrorCode::kInvalidArgument;
        case static_cast<score::result::ErrorCode>(BuilderErrorCode::kBuildFailed):
        default:
            return BuilderErrorCode::kBuildFailed;
    }
}

std::string_view BuilderErrorDomain::MessageFor(const score::result::ErrorCode& code) const noexcept
{
    switch (ToBuilderErrorCode(code))
    {
        case BuilderErrorCode::kServiceAlreadyOffered:
            return "Service already offered";
        case BuilderErrorCode::kServiceConfigurationMismatch:
            return "Service configuration mismatch";
        case BuilderErrorCode::kServiceDebouncingConfigurationInconsistent:
            return "Service debouncing configuration inconsistent";
        case BuilderErrorCode::kInvalidArgument:
            return "Invalid argument";
        case BuilderErrorCode::kBuildFailed:
        default:
            return "Build failed";
    }
}

const score::result::ErrorDomain& GetBuilderErrorDomain() noexcept
{
    return kErrorDomain;
}

score::result::Error MakeError(const BuilderErrorCode code, const std::string_view user_message) noexcept
{
    return {static_cast<score::result::ErrorCode>(code), kErrorDomain, user_message};
}

}  // namespace score::mw::diag
