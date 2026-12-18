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
/// @brief Implement the mw::diag error domain.

#include "score/mw/diag/error.h"

namespace score::mw::diag
{

namespace
{

constexpr ErrorDomain kErrorDomain{};

}  // namespace

ErrorCode ToErrorCode(const score::result::ErrorCode& code) noexcept
{
    switch (code)
    {
        case static_cast<score::result::ErrorCode>(ErrorCode::kAlreadyOffered):
            return ErrorCode::kAlreadyOffered;
        case static_cast<score::result::ErrorCode>(ErrorCode::kConfigurationMismatch):
            return ErrorCode::kConfigurationMismatch;
        case static_cast<score::result::ErrorCode>(ErrorCode::kDebouncingConfigurationInconsistent):
            return ErrorCode::kDebouncingConfigurationInconsistent;
        case static_cast<score::result::ErrorCode>(ErrorCode::kInvalidArgument):
            return ErrorCode::kInvalidArgument;
        case static_cast<score::result::ErrorCode>(ErrorCode::kGenericError):
        default:
            return ErrorCode::kGenericError;
    }
}

std::string_view ErrorDomain::MessageFor(const score::result::ErrorCode& code) const noexcept
{
    switch (ToErrorCode(code))
    {
        case ErrorCode::kAlreadyOffered:
            return "Already offered";
        case ErrorCode::kConfigurationMismatch:
            return "Configuration mismatch";
        case ErrorCode::kDebouncingConfigurationInconsistent:
            return "Debouncing configuration inconsistent";
        case ErrorCode::kInvalidArgument:
            return "Invalid argument";
        case ErrorCode::kGenericError:
        default:
            return "Generic error!";
    }
}

const score::result::ErrorDomain& GetErrorDomain() noexcept
{
    return kErrorDomain;
}

score::result::Error MakeError(const ErrorCode code, const std::string_view user_message) noexcept
{
    return {static_cast<score::result::ErrorCode>(code), kErrorDomain, user_message};
}

}  // namespace score::mw::diag
