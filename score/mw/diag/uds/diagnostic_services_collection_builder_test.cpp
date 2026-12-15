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

#include "score/mw/diag/uds/diagnostic_services_collection_builder_mock.h"
#include "score/mw/diag/uds/generic_data_identifier_mock.h"
#include "score/mw/diag/uds/generic_service_mock.h"
#include "score/mw/diag/uds/read_data_by_identifier_mock.h"
#include "score/mw/diag/uds/routine_control_mock.h"
#include "score/mw/diag/uds/service_validation_mock.h"
#include "score/mw/diag/uds/write_data_by_identifier_mock.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <type_traits>
#include <variant>

namespace score::mw::diag::uds::test
{
namespace
{

class UnrelatedReadAndWrite : public ReadDataByIdentifier, public WriteDataByIdentifier
{
};

class AmbiguousService : public GenericService, public RoutineControl
{
};

class AmbiguousValidator : public GenericService, public AsyncServiceValidation
{
};

class AmbiguousCombinedService : public GenericDataIdentifier, public RoutineControl
{
};

class ReaderWithArgument : public SimpleReadDataByIdentifierMock
{
  public:
    explicit ReaderWithArgument(int value) : value_{value} {}
    int value_;
};

template <typename T, typename = void>
struct CanRegister : std::false_type
{
};

template <typename T>
struct CanRegister<T, std::void_t<decltype(std::declval<DiagnosticServicesCollectionBuilder&>().With<T>("id"))>>
    : std::true_type
{
};

static_assert(!CanRegister<int>::value);
static_assert(!CanRegister<UnrelatedReadAndWrite>::value);
static_assert(!CanRegister<AmbiguousService>::value);
static_assert(!CanRegister<AmbiguousValidator>::value);
static_assert(!CanRegister<AmbiguousCombinedService>::value);
static_assert(CanRegister<GenericDataIdentifierMock>::value);
static_assert(CanRegister<SimpleGenericDataIdentifierMock>::value);
static_assert(CanRegister<AsyncServiceValidationMock>::value);
static_assert(CanRegister<ServiceValidationMock>::value);

using ::testing::_;
using ::testing::NiceMock;

TEST(DiagnosticServicesCollectionBuilderTest, RegistersBothCombinedIdentifierInterfaces)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    EXPECT_CALL(builder, WithService("full", _, std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<GenericDataIdentifier>>(service));
            return builder;
        });
    EXPECT_CALL(builder, WithService("simple", _, std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<SimpleGenericDataIdentifier>>(service));
            return builder;
        });

    builder.With<NiceMock<GenericDataIdentifierMock>>("full").With<NiceMock<SimpleGenericDataIdentifierMock>>("simple");
}

TEST(DiagnosticServicesCollectionBuilderTest, RegistersWriteAndGenericServices)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    EXPECT_CALL(builder, WithService("write", _, std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service_holder,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<WriteDataByIdentifier>>(service_holder));
            return builder;
        });
    EXPECT_CALL(builder, WithService("generic", _, std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service_holder,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<GenericService>>(service_holder));
            return builder;
        });

    builder.With<NiceMock<SimpleWriteDataByIdentifierMock>>("write").With<NiceMock<SimpleGenericServiceMock>>(
        "generic");
}

TEST(DiagnosticServicesCollectionBuilderTest, RegistersRoutineTimeout)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    const auto timeout = std::chrono::milliseconds{1500};
    EXPECT_CALL(builder,
                WithService("routine", _, std::optional<std::chrono::milliseconds>{std::chrono::milliseconds{1500}}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<RoutineControl>>(service));
            return builder;
        });

    builder.With<NiceMock<SimpleRoutineControlMock>>("routine", timeout);
}

TEST(DiagnosticServicesCollectionBuilderTest, RegistersServiceValidator)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    EXPECT_CALL(builder, WithService(_, _, std::optional<std::chrono::milliseconds>{}))
        .Times(2)
        .WillRepeatedly([&](std::string_view,
                            DiagnosticServicesCollectionBuilder::ServiceHolder service,
                            auto) -> DiagnosticServicesCollectionBuilder& {
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<AsyncServiceValidation>>(service));
            return builder;
        });

    builder.With<NiceMock<AsyncServiceValidationMock>>("full-validator")
        .With<NiceMock<ServiceValidationMock>>("simple-validator");
}

TEST(DiagnosticServicesCollectionBuilderTest, ForwardsConstructorArguments)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    EXPECT_CALL(builder, WithService("reader", _, std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder service,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            const auto& reader = std::get<std::unique_ptr<ReadDataByIdentifier>>(service);
            const auto* typed_reader = dynamic_cast<const ReaderWithArgument*>(reader.get());
            EXPECT_NE(typed_reader, nullptr);
            if (typed_reader != nullptr)
            {
                EXPECT_EQ(typed_reader->value_, 42);
            }
            return builder;
        });

    builder.With<NiceMock<ReaderWithArgument>>("reader", 42);
}

}  // namespace
}  // namespace score::mw::diag::uds::test
