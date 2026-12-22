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

#include "score/mw/diag/error.h"
#include "score/mw/diag/uds/diagnostic_service_mock.h"
#include "score/mw/diag/uds/diagnostic_services_collection_builder_impl.h"
#include "score/mw/diag/uds/diagnostic_services_collection_builder_mock.h"
#include "score/mw/diag/uds/generic_data_identifier_mock.h"
#include "score/mw/diag/uds/generic_service_mock.h"
#include "score/mw/diag/uds/negative_response_code.h"
#include "score/mw/diag/uds/read_data_by_identifier_mock.h"
#include "score/mw/diag/uds/routine_control_mock.h"
#include "score/mw/diag/uds/service_validation_mock.h"
#include "score/mw/diag/uds/write_data_by_identifier_mock.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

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

class AmbiguousValidator : public GenericService, public ServiceValidation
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

/// Hands out DiagnosticServiceMock instances from the factory. Tests set expectations on mocks obtained
/// from Add() before registering; specifiers without a pre-added mock get a default NiceMock.
struct FactoryProbe
{
    std::map<std::string, std::unique_ptr<DiagnosticServiceMock>, std::less<>> services;
    std::vector<std::string> created;
    std::optional<std::chrono::milliseconds> last_timeout;

    DiagnosticServiceMock& Add(const std::string& specifier)
    {
        auto& slot = services[specifier];
        slot = std::make_unique<::testing::NiceMock<DiagnosticServiceMock>>();
        return *slot;
    }

    DiagnosticServiceFactory MakeFactory()
    {
        return [this](std::string_view specifier,
                      DiagnosticServicesCollectionBuilder::ServiceHolder,
                      std::optional<std::chrono::milliseconds> timeout) -> std::unique_ptr<DiagnosticService> {
            created.emplace_back(specifier);
            last_timeout = timeout;
            if (const auto found = services.find(specifier); found != services.end() && found->second != nullptr)
            {
                return std::move(found->second);
            }
            return std::make_unique<::testing::NiceMock<DiagnosticServiceMock>>();
        };
    }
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
static_assert(CanRegister<ServiceValidationMock>::value);
static_assert(CanRegister<SimpleServiceValidationMock>::value);

using ::testing::_;
using ::testing::AtMost;
using ::testing::NiceMock;
using ::testing::Return;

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
            EXPECT_TRUE(std::holds_alternative<std::unique_ptr<ServiceValidation>>(service));
            return builder;
        });

    builder.With<NiceMock<ServiceValidationMock>>("full-validator")
        .With<NiceMock<SimpleServiceValidationMock>>("simple-validator");
}

TEST(DiagnosticServicesCollectionBuilderTest, ServiceOfTypeMatchesTheRegisteredHandlerType)
{
    NiceMock<DiagnosticServicesCollectionBuilderMock> builder;
    EXPECT_CALL(
        builder,
        WithService("generic", ServiceOfType<SimpleGenericServiceMock>(), std::optional<std::chrono::milliseconds>{}))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            return builder;
        });
    EXPECT_CALL(builder, WithService("not-a-routine", ::testing::Not(ServiceOfType<SimpleRoutineControlMock>()), _))
        .WillOnce([&](std::string_view,
                      DiagnosticServicesCollectionBuilder::ServiceHolder,
                      auto) -> DiagnosticServicesCollectionBuilder& {
            return builder;
        });

    builder.With<NiceMock<SimpleGenericServiceMock>>("generic").With<NiceMock<SimpleGenericServiceMock>>(
        "not-a-routine");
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

TEST(DiagnosticServicesCollectionBuilderImplTest, ReturnsInvalidArgumentAndResetsBuilderWhenSpecifierIsDuplicated)
{
    FactoryProbe probe;
    auto& service = probe.Add("duplicate");
    EXPECT_CALL(service, StartService()).Times(0);
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("duplicate")
        .With<NiceMock<SimpleReadDataByIdentifierMock>>("duplicate");

    auto result = builder.TryBuild();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ToBuilderErrorCode(*result.error()), BuilderErrorCode::kInvalidArgument);
    EXPECT_EQ(result.error().UserMessage(), "An instance specifier got registered more than once");
    EXPECT_EQ(probe.created, std::vector<std::string>{"duplicate"});

    auto second_result = builder.With<NiceMock<SimpleGenericServiceMock>>("duplicate").TryBuild();

    EXPECT_TRUE(second_result.has_value());
}

TEST(DiagnosticServicesCollectionBuilderImplTest, StartsAllServicesAndReturnsCollection)
{
    FactoryProbe probe;
    auto& service_a = probe.Add("a");
    auto& service_b = probe.Add("b");
    EXPECT_CALL(service_a, StartService()).WillOnce(Return(score::Result<void>{}));
    EXPECT_CALL(service_b, StartService()).WillOnce(Return(score::Result<void>{}));
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("a").With<NiceMock<SimpleGenericServiceMock>>("b");

    auto result = builder.TryBuild();

    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result.value(), nullptr);
}

TEST(DiagnosticServicesCollectionBuilderImplTest, ReturnsErrorAndStopsAllServicesWhenOneFailsToStart)
{
    FactoryProbe probe;
    auto& service_a = probe.Add("a");
    auto& service_b = probe.Add("b");
    auto& service_c = probe.Add("c");
    EXPECT_CALL(service_a, StartService()).Times(AtMost(1)).WillRepeatedly(Return(score::Result<void>{}));
    EXPECT_CALL(service_c, StartService()).Times(AtMost(1)).WillRepeatedly(Return(score::Result<void>{}));
    EXPECT_CALL(service_b, StartService()).WillOnce([]() -> score::Result<void> {
        return score::MakeUnexpected(NegativeResponseCode::GeneralReject);
    });
    EXPECT_CALL(service_a, StopService()).Times(1);
    EXPECT_CALL(service_b, StopService()).Times(1);
    EXPECT_CALL(service_c, StopService()).Times(1);
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("a")
        .With<NiceMock<SimpleGenericServiceMock>>("b")
        .With<NiceMock<SimpleGenericServiceMock>>("c");

    auto result = builder.TryBuild();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ToNegativeResponseCode(*result.error()), NegativeResponseCode::GeneralReject);
}

TEST(DiagnosticServicesCollectionBuilderImplTest, SucceedsWhenRetriedAfterAPreviousFailure)
{
    FactoryProbe probe;
    auto& failing = probe.Add("a");
    EXPECT_CALL(failing, StartService()).WillOnce([]() -> score::Result<void> {
        return score::MakeUnexpected(NegativeResponseCode::GeneralReject);
    });
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("a");
    ASSERT_FALSE(builder.TryBuild().has_value());

    auto second_result = builder.With<NiceMock<SimpleGenericServiceMock>>("a").TryBuild();

    EXPECT_TRUE(second_result.has_value());
}

TEST(DiagnosticServicesCollectionBuilderImplTest, CollectionStopsAllServicesOnlyWhenDestroyed)
{
    FactoryProbe probe;
    auto& service_a = probe.Add("a");
    auto& service_b = probe.Add("b");
    EXPECT_CALL(service_a, StopService()).Times(1);
    EXPECT_CALL(service_b, StopService()).Times(1);
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("a").With<NiceMock<SimpleGenericServiceMock>>("b");

    {
        auto result = builder.TryBuild();
        ASSERT_TRUE(result.has_value());
    }
}

TEST(DiagnosticServicesCollectionBuilderImplTest, ForwardsRoutineTimeoutToFactory)
{
    FactoryProbe probe;
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};

    builder.With<NiceMock<SimpleRoutineControlMock>>("routine", std::chrono::milliseconds{1500});

    ASSERT_TRUE(builder.TryBuild().has_value());
    EXPECT_EQ(probe.last_timeout, std::optional<std::chrono::milliseconds>{std::chrono::milliseconds{1500}});
}

TEST(DiagnosticServicesCollectionBuilderImplTest, BuiltCollectionFindsServicesBySpecifier)
{
    FactoryProbe probe;
    DiagnosticServicesCollectionBuilderImpl builder{probe.MakeFactory()};
    builder.With<NiceMock<SimpleGenericServiceMock>>("a").With<NiceMock<SimpleGenericServiceMock>>("b");

    auto result = builder.TryBuild();
    ASSERT_TRUE(result.has_value());

    const auto service_a = result.value()->GetServiceBySpecifier("a");
    const auto service_b = result.value()->GetServiceBySpecifier("b");
    ASSERT_TRUE(service_a.has_value());
    ASSERT_TRUE(service_b.has_value());
    EXPECT_NE(service_a.value(), nullptr);
    EXPECT_NE(service_a.value(), service_b.value());

    const auto missing = result.value()->GetServiceBySpecifier("missing");
    ASSERT_FALSE(missing.has_value());
    EXPECT_EQ(ToBuilderErrorCode(*missing.error()), BuilderErrorCode::kInvalidArgument);
}

}  // namespace
}  // namespace score::mw::diag::uds::test
