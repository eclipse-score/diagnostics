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

/// @file diagnostic_service.h
/// @brief Defines lifecycle operations shared by offered diagnostic services.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_H

#include "score/result/result.h"

namespace score::mw::diag::uds
{

/// Backend-provided lifecycle control for a registered diagnostic service.
/// This interface lets a collection manage different kinds of services uniformly.
class DiagnosticService
{
  public:
    virtual ~DiagnosticService() noexcept = default;

    /// Offers the service so the backend can dispatch matching diagnostic requests.
    /// @return Success when the service is offered; otherwise, the backend error.
    ///         An unsuccessful offer leaves the service unavailable.
    [[nodiscard]] virtual score::Result<void> StartService() = 0;

    /// Withdraws the service from the backend. Has no effect if it is not offered.
    virtual void StopService() noexcept = 0;

  protected:
    constexpr DiagnosticService() noexcept = default;
    constexpr DiagnosticService(const DiagnosticService&) noexcept = default;
    constexpr DiagnosticService(DiagnosticService&&) noexcept = default;
    DiagnosticService& operator=(const DiagnosticService&) & noexcept = default;
    DiagnosticService& operator=(DiagnosticService&&) & noexcept = default;
};

}  // namespace score::mw::diag::uds

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_H
