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

/// @file diagnostic_services_collection.h
/// @brief Defines the lifetime and lookup interface for offered UDS services.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_H

#include "score/mw/diag/uds/diagnostic_service.h"

#include <string_view>

namespace score::mw::diag::uds
{

/// Keeps its registered diagnostic services offered for the lifetime of the collection.
/// Destroying the collection withdraws those services from the diagnostic backend.
class DiagnosticServicesCollection
{
  public:
    virtual ~DiagnosticServicesCollection() noexcept = default;

    /// Finds an offered service using the identifier supplied during registration.
    /// @param specifier Identifier supplied to the builder.
    /// @return A pointer to the owned service, or an error if no service matches.
    ///         The pointer is valid only while this collection remains alive.
    [[nodiscard]] virtual score::Result<DiagnosticService*> GetServiceBySpecifier(std::string_view specifier) const = 0;

  protected:
    constexpr DiagnosticServicesCollection() noexcept = default;
    constexpr DiagnosticServicesCollection(const DiagnosticServicesCollection&) noexcept = default;
    constexpr DiagnosticServicesCollection(DiagnosticServicesCollection&&) noexcept = default;
    DiagnosticServicesCollection& operator=(const DiagnosticServicesCollection&) & noexcept = default;
    DiagnosticServicesCollection& operator=(DiagnosticServicesCollection&&) & noexcept = default;
};

}  // namespace score::mw::diag::uds

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_H
