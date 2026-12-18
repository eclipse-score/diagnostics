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

/// @file diagnostic_services_collection_builder_impl.h
/// @brief Backend-neutral implementation of diagnostic service registration and collection lifecycle.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_IMPL_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_IMPL_H

#include "score/mw/diag/uds/diagnostic_service.h"
#include "score/mw/diag/uds/diagnostic_services_collection.h"
#include "score/mw/diag/uds/diagnostic_services_collection_builder.h"
#include "score/result/result.h"

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace score::mw::diag::uds
{

/// Wraps a registered handler into the backend's DiagnosticService, which offers it to the diagnostic stack
/// once started. The factory takes over ownership of the handler and must return a non-null service.
using DiagnosticServiceFactory =
    std::function<std::unique_ptr<DiagnosticService>(std::string_view,
                                                     DiagnosticServicesCollectionBuilder::ServiceHolder,
                                                     std::optional<std::chrono::milliseconds>)>;

class DiagnosticServicesCollectionBuilderImpl final : public DiagnosticServicesCollectionBuilder
{
  public:
    /// @param service_factory Backend adapter creating the DiagnosticService of each registered handler.
    ///                        Must not be empty.
    explicit DiagnosticServicesCollectionBuilderImpl(DiagnosticServiceFactory service_factory);

    DiagnosticServicesCollectionBuilderImpl(const DiagnosticServicesCollectionBuilderImpl&) = delete;
    DiagnosticServicesCollectionBuilderImpl(DiagnosticServicesCollectionBuilderImpl&&) = default;
    DiagnosticServicesCollectionBuilderImpl& operator=(const DiagnosticServicesCollectionBuilderImpl&) = delete;
    DiagnosticServicesCollectionBuilderImpl& operator=(DiagnosticServicesCollectionBuilderImpl&&) = default;
    ~DiagnosticServicesCollectionBuilderImpl() = default;

    /// Makes the With<T>() templates of the base class, the API to register diagnostic services, visible here.
    using DiagnosticServicesCollectionBuilder::With;

    /// Builds the DiagnosticServicesCollection, trying to offer all registered diagnostic services.
    /// If any service fails to start, all other already started ones will be stopped (StopService() is
    /// invoked on all services, which is a no-op for those not yet offered). The first encountered
    /// error during the offer attempts will get returned then. The order in which the services are offered is
    /// unspecified.
    /// Each instance specifier must be registered only once, since services are looked up by it in the built
    /// collection. Otherwise nothing is offered and an error is returned.
    [[nodiscard]] score::Result<std::unique_ptr<DiagnosticServicesCollection>> TryBuild() override;

  private:
    /// Wraps the handler into a DiagnosticService through the factory and stores it for offering in TryBuild().
    DiagnosticServicesCollectionBuilder& WithService(
        std::string_view instance_specifier,
        ServiceHolder service_holder,
        std::optional<std::chrono::milliseconds> diag_session_timeout) override;

    void StopAll();

    DiagnosticServiceFactory service_factory_;

    /// The diagnostic services registered so far by their instance specifier.
    std::unordered_map<std::string, std::unique_ptr<DiagnosticService>> services_;

    /// Whether any instance specifier was registered more than once.
    bool has_duplicate_specifier_{false};
};

}  // namespace score::mw::diag::uds

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_IMPL_H
