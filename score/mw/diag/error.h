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

/// @file error.h
/// @brief Error codes and error domain reported when building and looking up diagnostic services.

#ifndef SCORE_MW_DIAG_ERROR_H
#define SCORE_MW_DIAG_ERROR_H

#include "score/result/error.h"
#include "score/result/error_code.h"
#include "score/result/error_domain.h"

#include <string_view>

namespace score::mw::diag
{

/// Errors of the diagnostic services builder and of the collections it builds.
/// They belong to their own error domain, distinct from the UDS negative response codes.
enum class BuilderErrorCode : score::result::ErrorCode
{
    /// A service with the same instance specifier is already offered. Reported when a service fails to start.
    kServiceAlreadyOffered = 1,
    /// A service does not match its configuration in the diagnostic model. Reported when a service fails to start.
    kServiceConfigurationMismatch = 2,
    /// The debouncing configuration of a service is inconsistent. Reported when a service fails to start.
    kServiceDebouncingConfigurationInconsistent = 3,
    /// An instance specifier was registered more than once, or no service is registered for it.
    kInvalidArgument = 5,
    /// Any other failure while building or offering the services.
    kBuildFailed = 7,
};

class BuilderErrorDomain final : public score::result::ErrorDomain
{
  public:
    std::string_view MessageFor(const score::result::ErrorCode& code) const noexcept override;
};

score::result::Error MakeError(const BuilderErrorCode code, const std::string_view user_message = "") noexcept;

const score::result::ErrorDomain& GetBuilderErrorDomain() noexcept;

BuilderErrorCode ToBuilderErrorCode(const score::result::ErrorCode& code) noexcept;

}  // namespace score::mw::diag

#endif  // SCORE_MW_DIAG_ERROR_H
