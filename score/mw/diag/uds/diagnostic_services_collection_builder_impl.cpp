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

/// @file diagnostic_services_collection_builder_impl.cpp
/// @brief Implements the diagnostic services collection builder, which offers all registered diagnostic
/// services and builds a collection from them.

#include "score/mw/diag/uds/diagnostic_services_collection_builder_impl.h"

#include "score/mw/diag/error.h"

#include <functional>
#include <utility>

namespace score::mw::diag::uds
{

namespace
{

/// Keeps its diagnostic services offered as long as it is alive and stops offering all of them when destroyed.
class DiagnosticServicesCollectionImpl final : public DiagnosticServicesCollection
{
  public:
    /// @param services the already offered diagnostic services by their instance specifier, whose offer is
    /// stopped on destruction.
    explicit DiagnosticServicesCollectionImpl(
        std::unordered_map<std::string, std::unique_ptr<DiagnosticService>> services)
        : DiagnosticServicesCollection(), services_{std::move(services)}
    {
    }

    DiagnosticServicesCollectionImpl(const DiagnosticServicesCollectionImpl&) = delete;
    DiagnosticServicesCollectionImpl(DiagnosticServicesCollectionImpl&&) noexcept = default;
    DiagnosticServicesCollectionImpl& operator=(const DiagnosticServicesCollectionImpl&) = delete;
    DiagnosticServicesCollectionImpl& operator=(DiagnosticServicesCollectionImpl&&) & noexcept = default;

    ~DiagnosticServicesCollectionImpl() noexcept override
    {
        for (auto& entry : services_)
        {
            entry.second->StopService();
        }
    }

    [[nodiscard]] score::Result<DiagnosticService*> GetServiceBySpecifier(
        const std::string_view specifier) const override
    {
        const auto it = services_.find(std::string{specifier});
        if (it == services_.end())
        {
            return score::MakeUnexpected<DiagnosticService*>(
                MakeError(BuilderErrorCode::kInvalidArgument, "No diagnostic service registered for the specifier"));
        }
        return it->second.get();
    }

  private:
    std::unordered_map<std::string, std::unique_ptr<DiagnosticService>> services_;
};

/// Starts every service in @p services, stopping at the first failure.
/// @return The first failing StartService() result, or a success result if all services were started successfully.
score::Result<void> StartServices(std::unordered_map<std::string, std::unique_ptr<DiagnosticService>>& services)
{
    for (auto& service : services)
    {
        if (auto result = service.second->StartService(); !result.has_value())
        {
            return result;
        }
    }
    return {};
}

}  // namespace

DiagnosticServicesCollectionBuilderImpl::DiagnosticServicesCollectionBuilderImpl(
    DiagnosticServiceFactory service_factory)
    : service_factory_{std::move(service_factory)}
{
}

DiagnosticServicesCollectionBuilder& DiagnosticServicesCollectionBuilderImpl::WithService(
    const std::string_view instance_specifier,
    ServiceHolder service_holder,
    const std::optional<std::chrono::milliseconds> diag_session_timeout)
{
    const auto [it, inserted] = services_.try_emplace(std::string{instance_specifier}, nullptr);
    if (!inserted)
    {
        has_duplicate_specifier_ = true;
        return *this;
    }
    it->second = std::invoke(service_factory_, instance_specifier, std::move(service_holder), diag_session_timeout);
    return *this;
}

score::Result<std::unique_ptr<DiagnosticServicesCollection>> DiagnosticServicesCollectionBuilderImpl::TryBuild()
{
    if (has_duplicate_specifier_)
    {
        has_duplicate_specifier_ = false;
        services_.clear();
        return score::MakeUnexpected<std::unique_ptr<DiagnosticServicesCollection>>(
            MakeError(BuilderErrorCode::kInvalidArgument, "An instance specifier got registered more than once"));
    }

    if (auto result = StartServices(services_); !result.has_value())
    {
        StopAll();
        services_.clear();
        return score::MakeUnexpected<std::unique_ptr<DiagnosticServicesCollection>>(std::move(result).error());
    }

    return std::make_unique<DiagnosticServicesCollectionImpl>(std::move(services_));
}

void DiagnosticServicesCollectionBuilderImpl::StopAll()
{
    for (auto& service : services_)
    {
        service.second->StopService();
    }
}

}  // namespace score::mw::diag::uds
