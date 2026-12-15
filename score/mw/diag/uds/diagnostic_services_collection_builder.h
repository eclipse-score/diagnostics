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

/// @file diagnostic_services_collection_builder.h
/// @brief Defines the interface for assembling a collection of UDS services.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_H

#include "score/mw/diag/uds/diagnostic_services_collection.h"
#include "score/mw/diag/uds/generic_data_identifier.h"
#include "score/mw/diag/uds/generic_service.h"
#include "score/mw/diag/uds/routine_control.h"
#include "score/mw/diag/uds/service_validation.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace score::mw::diag::uds
{

namespace detail
{

/// Determines whether a service type has an unambiguous registration interface.
/// A combined data identifier is registered as a whole; a type implementing
/// unrelated read and write interfaces, or multiple service categories, is rejected.
template <typename... Interfaces>
struct ServiceInterfaces
{
    using Holder = std::variant<std::unique_ptr<Interfaces>...>;

    template <typename Interface, typename T>
    static constexpr bool IsMostDerivedMatch() noexcept
    {
        return std::is_convertible_v<T*, Interface*> &&
               !((!std::is_same_v<Interface, Interfaces> && std::is_convertible_v<Interfaces*, Interface*> &&
                  std::is_convertible_v<T*, Interfaces*>) ||
                 ...);
    }

    template <typename T>
    static constexpr bool IsSupported() noexcept
    {
        return (0U + ... + static_cast<unsigned>(IsMostDerivedMatch<Interfaces, T>())) == 1U;
    }

    template <typename T>
    static constexpr std::size_t MatchIndex() noexcept
    {
        constexpr std::array<bool, sizeof...(Interfaces)> matches{IsMostDerivedMatch<Interfaces, T>()...};
        for (std::size_t index = 0U; index < matches.size(); ++index)
        {
            if (matches[index])
            {
                return index;
            }
        }
        return matches.size();
    }

    template <typename T>
    using InterfaceOf = typename std::variant_alternative_t<MatchIndex<T>(), Holder>::element_type;
};

}  // namespace detail

/// Backend-independent API for constructing and offering diagnostic services.
/// The With<T>() overloads construct handlers and pass ownership to WithService(),
/// which is supplied by the backend or a mock.
class DiagnosticServicesCollectionBuilder
{
  private:
    using SupportedInterfaces = detail::ServiceInterfaces<ReadDataByIdentifier,
                                                          WriteDataByIdentifier,
                                                          GenericDataIdentifier,
                                                          SimpleGenericDataIdentifier,
                                                          RoutineControl,
                                                          GenericService,
                                                          AsyncServiceValidation>;

  public:
    /// Owns a handler together with the interface used for registration.
    using ServiceHolder = SupportedInterfaces::Holder;

    constexpr DiagnosticServicesCollectionBuilder() noexcept = default;
    virtual ~DiagnosticServicesCollectionBuilder() noexcept = default;

    /// Constructs a handler and adds it to the builder.
    /// @tparam TypeToConstruct Handler type implementing one supported service interface.
    /// @param instance_specifier Identifier used to register and later look up the service.
    ///                           Each identifier must be used at most once.
    /// @param args Arguments forwarded to the handler's constructor.
    /// @return This builder, allowing additional registrations to be chained.
    template <typename TypeToConstruct, typename... Args>
    std::enable_if_t<SupportedInterfaces::IsSupported<TypeToConstruct>(), DiagnosticServicesCollectionBuilder&> With(
        const std::string_view instance_specifier,
        Args&&... args)
    {
        return WithService(instance_specifier, MakeService<TypeToConstruct>(std::forward<Args>(args)...), std::nullopt);
    }

    /// Constructs and registers a routine with a diagnostic session timeout.
    /// @param instance_specifier Identifier used to register and later look up the routine.
    /// @param diag_session_timeout S3 idle period after which the backend switches to the
    ///                             default diagnostic session if no keep-alive is received.
    ///                             The period is applied when the routine is started.
    /// @param args Arguments forwarded to the routine's constructor.
    /// @return This builder, allowing additional registrations to be chained.
    template <typename TypeToConstruct, typename... Args>
    std::enable_if_t<SupportedInterfaces::IsSupported<TypeToConstruct>() &&
                         std::is_convertible_v<TypeToConstruct*, RoutineControl*>,
                     DiagnosticServicesCollectionBuilder&>
    With(const std::string_view instance_specifier,
         const std::chrono::milliseconds diag_session_timeout,
         Args&&... args)
    {
        return WithService(
            instance_specifier, MakeService<TypeToConstruct>(std::forward<Args>(args)...), diag_session_timeout);
    }

    /// Attempts to offer the registered services and create their collection.
    /// The backend must withdraw any services already offered if an offer fails.
    /// Duplicate identifiers must fail before any service is offered.
    /// @return The collection on success, or an error describing the failure.
    [[nodiscard]] virtual score::Result<std::unique_ptr<DiagnosticServicesCollection>> TryBuild() = 0;

  protected:
    constexpr DiagnosticServicesCollectionBuilder(const DiagnosticServicesCollectionBuilder&) noexcept = default;
    DiagnosticServicesCollectionBuilder& operator=(const DiagnosticServicesCollectionBuilder&) & noexcept = default;
    constexpr DiagnosticServicesCollectionBuilder(DiagnosticServicesCollectionBuilder&&) noexcept = default;
    DiagnosticServicesCollectionBuilder& operator=(DiagnosticServicesCollectionBuilder&&) & noexcept = default;

  private:
    /// Transfers a constructed handler to the backend for later offering.
    /// @param instance_specifier Identifier associated with the handler.
    /// @param service_holder Owned handler tagged with its registration interface.
    /// @param diag_session_timeout Optional S3 timeout, used only for routine controls.
    virtual DiagnosticServicesCollectionBuilder& WithService(
        std::string_view instance_specifier,
        ServiceHolder service_holder,
        std::optional<std::chrono::milliseconds> diag_session_timeout) = 0;

    template <typename TypeToConstruct, typename... Args>
    static ServiceHolder MakeService(Args&&... args)
    {
        using ServiceInterface = SupportedInterfaces::InterfaceOf<TypeToConstruct>;
        return ServiceHolder{std::in_place_type<std::unique_ptr<ServiceInterface>>,
                             std::make_unique<TypeToConstruct>(std::forward<Args>(args)...)};
    }
};

}  // namespace score::mw::diag::uds

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_H
