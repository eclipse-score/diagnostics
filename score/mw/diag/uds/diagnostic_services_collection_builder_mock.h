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

/// @file diagnostic_services_collection_builder_mock.h
/// @brief Provides mock registration and build operations for UDS service tests.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_MOCK_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_MOCK_H

#include "score/mw/diag/uds/diagnostic_services_collection_builder.h"

#include <gmock/gmock.h>

#include <chrono>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

namespace score::mw::diag::uds::test
{

/// Mock backend for the builder; tests configure expectations for the virtual operations.
class DiagnosticServicesCollectionBuilderMock : public DiagnosticServicesCollectionBuilder
{
  public:
    MOCK_METHOD(DiagnosticServicesCollectionBuilder&,
                WithService,
                (std::string_view, ServiceHolder, std::optional<std::chrono::milliseconds>),
                (override));
    MOCK_METHOD((score::Result<std::unique_ptr<DiagnosticServicesCollection>>), TryBuild, (), (override));
};

/// Matches a registered service which is (derived from) the given user-implemented type T.
template <typename T>
::testing::Matcher<DiagnosticServicesCollectionBuilder::ServiceHolder> ServiceOfType()
{
    return ::testing::Truly([](const DiagnosticServicesCollectionBuilder::ServiceHolder& service_holder) {
        return std::visit(
            [](const auto& service_instance) {
                return dynamic_cast<const T*>(service_instance.get()) != nullptr;
            },
            service_holder);
    });
}

}  // namespace score::mw::diag::uds::test

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICES_COLLECTION_BUILDER_MOCK_H
