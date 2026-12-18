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
/// @brief Error codes and error domain of the mw::diag module.

#ifndef SCORE_MW_DIAG_ERROR_H
#define SCORE_MW_DIAG_ERROR_H

#include "score/result/error.h"
#include "score/result/error_code.h"
#include "score/result/error_domain.h"

#include <string_view>

namespace score::mw::diag
{

enum class ErrorCode : score::result::ErrorCode
{
    kAlreadyOffered = 1,
    kConfigurationMismatch = 2,
    kDebouncingConfigurationInconsistent = 3,
    kInvalidArgument = 5,
    kGenericError = 7,
};

class ErrorDomain final : public score::result::ErrorDomain
{
  public:
    std::string_view MessageFor(const score::result::ErrorCode& code) const noexcept override;
};

score::result::Error MakeError(const ErrorCode code, const std::string_view user_message = "") noexcept;

const score::result::ErrorDomain& GetErrorDomain() noexcept;

ErrorCode ToErrorCode(const score::result::ErrorCode& code) noexcept;

}  // namespace score::mw::diag

#endif  // SCORE_MW_DIAG_ERROR_H
