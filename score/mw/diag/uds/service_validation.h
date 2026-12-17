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

/// @file service_validation.h
/// @brief Interfaces for checking requests and reporting their completion.

#ifndef SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_H
#define SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_H

#include "score/mw/diag/byte_types.h"
#include "score/mw/diag/future.h"
#include "score/mw/diag/uds/meta_data.h"
#include "score/result/result.h"

#include <score/stop_token.hpp>

#include <cstdint>

namespace score::mw::diag::uds
{

/// Backend-invoked request validation and completion notifications.
/// Implementations may complete these operations asynchronously.
class ServiceValidation
{
  public:
    /// Result of handling and, where applicable, transmitting a diagnostic response.
    enum class RequestCompletionStatus : std::uint8_t
    {
        kPositiveResponseSent = 0x00,
        kPositiveResponseSendFailed = 0x01,
        kNegativeResponseSent = 0x02,
        kNegativeResponseSendFailed = 0x03,
        kPositiveResponseSuppressed = 0x04,
        kNegativeResponseSuppressed = 0x05,
        kCanceled = 0x06,
        kNoProcessingNoResponse = 0x07,
        kUnknown = 0x08,
    };

    virtual ~ServiceValidation() noexcept = default;

    /// Checks a request before dispatch. The payload includes the service identifier.
    /// @return A future with success if processing may continue, or an error to reject it.
    virtual Future<score::Result<void>> ValidateIncomingRequest(ByteView payload,
                                                                const MetaData& meta_data,
                                                                score::cpp::stop_token stop_token) = 0;

    /// Reports the request's final status to the application.
    /// @return A future containing success or an error from the completion handler.
    virtual Future<score::Result<void>> ConfirmCompletedRequest(RequestCompletionStatus status,
                                                                const MetaData& meta_data,
                                                                score::cpp::stop_token stop_token) = 0;

  protected:
    constexpr ServiceValidation() noexcept = default;
    ServiceValidation(const ServiceValidation&) noexcept = default;
    ServiceValidation(ServiceValidation&&) noexcept = default;
    ServiceValidation& operator=(const ServiceValidation&) & noexcept = default;
    ServiceValidation& operator=(ServiceValidation&&) & noexcept = default;
};

/// Adapter for validation and completion handlers that do not block.
class SimpleServiceValidation : public ServiceValidation
{
  public:
    using RequestCompletionStatus = ServiceValidation::RequestCompletionStatus;

    virtual score::Result<void> ValidateIncomingRequest(ByteView payload, const MetaData& meta_data) = 0;
    virtual score::Result<void> ConfirmCompletedRequest(RequestCompletionStatus status, const MetaData& meta_data) = 0;

    virtual ~SimpleServiceValidation() noexcept = default;

  protected:
    constexpr SimpleServiceValidation() noexcept = default;
    SimpleServiceValidation(const SimpleServiceValidation&) noexcept = default;
    SimpleServiceValidation(SimpleServiceValidation&&) noexcept = default;
    SimpleServiceValidation& operator=(const SimpleServiceValidation&) & noexcept = default;
    SimpleServiceValidation& operator=(SimpleServiceValidation&&) & noexcept = default;

  private:
    Future<score::Result<void>> ValidateIncomingRequest(ByteView payload,
                                                        const MetaData& meta_data,
                                                        score::cpp::stop_token /*stop_token*/) override final
    {
        return WrapAsFuture(ValidateIncomingRequest(payload, meta_data));
    }

    Future<score::Result<void>> ConfirmCompletedRequest(RequestCompletionStatus status,
                                                        const MetaData& meta_data,
                                                        score::cpp::stop_token /*stop_token*/) override final
    {
        return WrapAsFuture(ConfirmCompletedRequest(status, meta_data));
    }
};

}  // namespace score::mw::diag::uds

#endif  // SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_H
