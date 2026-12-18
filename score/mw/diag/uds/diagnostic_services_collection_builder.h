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
#include "score/mw/diag/uds/read_data_by_identifier.h"
#include "score/mw/diag/uds/routine_control.h"
#include "score/mw/diag/uds/service_validation.h"
#include "score/mw/diag/uds/write_data_by_identifier.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace score::mw::diag::uds
{

namespace detail
{

/// Compile-time mapping from a user-implemented service type to the interface it gets registered as.
/// A type maps to the most derived interface of @p Interfaces it implements. Exactly one such interface
/// must exist, e.g. a type implementing GenericDataIdentifier maps to it and not to the (base) read/write
/// interfaces, while a type implementing both read and write interfaces without being a
/// GenericDataIdentifier is ambiguous and therefore rejected.
template <typename... Interfaces>
struct ServiceInterfaces
{
    /// Owning, type-erased holder of a service registered through exactly one of @p Interfaces.
    using Holder = std::variant<std::unique_ptr<Interfaces>...>;

    /// Whether @p Interface is the most derived of @p Interfaces implemented by @p T, i.e. @p T implements it
    /// and does not implement any interface deriving from it.
    template <typename Interface, typename T>
    static constexpr bool IsMostDerivedMatch() noexcept
    {
        // Interface matches T if both conditions hold:
        // 1. T implements Interface.
        // 2. T does not implement a more specific interface. A more specific interface is another interface from the
        //    list (called "Interfaces" below) that derives from Interface, and that T implements as well.
        //
        // Example: T implements GenericDataIdentifier, which derives from ReadDataByIdentifier. T matches
        // GenericDataIdentifier only. ReadDataByIdentifier does not match, as the more specific
        // GenericDataIdentifier is implemented by T.
        //
        // Note: std::is_base_of<X, X> is true. Hence the is_same check, which keeps an interface from counting as
        // more specific than itself. Without it no interface would ever match.
        return std::conjunction_v<
            std::is_base_of<Interface, T>,
            std::negation<std::disjunction<std::conjunction<std::negation<std::is_same<Interface, Interfaces>>,
                                                            std::is_base_of<Interface, Interfaces>,
                                                            std::is_base_of<Interfaces, T>>...>>>;
    }

    /// All interfaces @p T matches as pointers (interfaces are abstract), found by concatenating one
    /// single-element or empty tuple per interface.
    template <typename T>
    using Matches = decltype(std::tuple_cat(
        std::conditional_t<IsMostDerivedMatch<Interfaces, T>(), std::tuple<Interfaces*>, std::tuple<>>{}...));

    /// Whether @p T can be registered, i.e. it matches exactly one interface.
    /// Zero matches mean @p T implements none of @p Interfaces. Several matches mean @p T implements unrelated
    /// interfaces (e.g. read and write without being a GenericDataIdentifier) and is therefore ambiguous.
    template <typename T>
    static constexpr bool IsSupported() noexcept
    {
        return std::tuple_size_v<Matches<T>> == 1U;
    }

    /// The interface @p T gets registered as. Only valid if IsSupported is true for @p T.
    template <typename T>
    using InterfaceOf = std::remove_pointer_t<std::tuple_element_t<0U, Matches<T>>>;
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
                                                          ServiceValidation>;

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
    std::enable_if_t<std::conjunction_v<std::bool_constant<SupportedInterfaces::IsSupported<TypeToConstruct>()>,
                                        std::is_base_of<RoutineControl, TypeToConstruct>>,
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
