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
#include "score/opensovd-core/bridge/read_did.h"
#include "score/mw/diag/uds/negative_response_code.h"

#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

struct Completion
{
    std::mutex mutex;
    std::condition_variable changed;
    bool done{false};
    opensovd_read_status status{OPENSOVD_READ_FAILED};
    std::uint32_t code{0U};
    std::string json;

    bool Wait()
    {
        std::unique_lock<std::mutex> guard{mutex};
        return changed.wait_for(guard, std::chrono::seconds{2}, [this]() {
            return done;
        });
    }
};

struct opensovd_read_request
{
    std::shared_ptr<Completion> result;
};

struct opensovd_registry
{
    std::vector<opensovd_data_reader> readers;
    ~opensovd_registry()
    {
        for (auto& reader : readers)
        {
            reader.release(reader.context);
        }
    }
};

extern "C" opensovd_status opensovd_data_register(opensovd_registry* registry, const opensovd_data_reader* reader)
{
    registry->readers.push_back(*reader);
    return OPENSOVD_OK;
}

extern "C" opensovd_status opensovd_read_complete(opensovd_read_request* request,
                                                  opensovd_read_status status,
                                                  std::uint32_t code,
                                                  const std::uint8_t* data,
                                                  std::size_t size)
{
    std::unique_ptr<opensovd_read_request> owned{request};
    auto result = owned->result;
    {
        std::lock_guard<std::mutex> guard{result->mutex};
        result->status = status;
        result->code = code;
        if (size != 0U)
        {
            result->json.assign(reinterpret_cast<const char*>(data), size);
        }
        result->done = true;
    }
    result->changed.notify_all();
    return OPENSOVD_OK;
}

namespace
{
using score::mw::diag::ByteVector;
using score::mw::diag::Future;
using score::mw::diag::uds::MetaData;
using score::mw::diag::uds::NegativeResponseCode;
using score::mw::diag::uds::ReadDataByIdentifier;
using score::mw::diag::uds::Result;

struct Started
{
    opensovd_read_request* id;
    std::shared_ptr<Completion> result;
};

Started Start(opensovd_data_reader& reader)
{
    auto result = std::make_shared<Completion>();
    auto* request = new opensovd_read_request{result};
    reader.start(reader.context, request);
    return {request, result};
}

class DeferredReader final : public ReadDataByIdentifier
{
  public:
    Future<Result<ByteVector>> Read(const MetaData& metadata, score::cpp::stop_token token) override
    {
        std::lock_guard<std::mutex> guard{mutex};
        received_metadata = metadata;
        received_token = token;
        invoked = true;
        changed.notify_all();
        return promise.GetInterruptibleFuture().value();
    }

    bool Wait()
    {
        std::unique_lock<std::mutex> guard{mutex};
        return changed.wait_for(guard, std::chrono::seconds{2}, [this]() {
            return invoked;
        });
    }

    score::mw::diag::Promise<Result<ByteVector>> promise;
    MetaData received_metadata;
    score::cpp::stop_token received_token;
    std::mutex mutex;
    std::condition_variable changed;
    bool invoked{false};
};

class ImmediateReader final : public ReadDataByIdentifier
{
  public:
    explicit ImmediateReader(NegativeResponseCode nrc) : nrc_{nrc} {}
    Future<Result<ByteVector>> Read(const MetaData&, score::cpp::stop_token) override
    {
        return score::mw::diag::WrapAsFuture(Result<ByteVector>{score::MakeUnexpected(nrc_)});
    }

  private:
    NegativeResponseCode nrc_;
};

class GatedReader final : public ReadDataByIdentifier
{
  public:
    Future<Result<ByteVector>> Read(const MetaData&, score::cpp::stop_token) override
    {
        std::unique_lock<std::mutex> guard{mutex_};
        ++invocations_;
        changed_.notify_all();
        changed_.wait(guard, [this]() {
            return open_;
        });
        return promise_.GetInterruptibleFuture().value();
    }
    bool Wait()
    {
        std::unique_lock<std::mutex> guard{mutex_};
        return changed_.wait_for(guard, std::chrono::seconds{2}, [this]() {
            return invocations_ != 0U;
        });
    }
    void Open()
    {
        std::lock_guard<std::mutex> guard{mutex_};
        open_ = true;
        changed_.notify_all();
    }
    std::size_t Invocations()
    {
        std::lock_guard<std::mutex> guard{mutex_};
        return invocations_;
    }

  private:
    score::mw::diag::Promise<Result<ByteVector>> promise_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::size_t invocations_{0U};
    bool open_{false};
};

class ThrowingReader final : public ReadDataByIdentifier
{
  public:
    Future<Result<ByteVector>> Read(const MetaData&, score::cpp::stop_token) override
    {
        throw std::runtime_error{"handler failure"};
    }
};

::opensovd::ReaderOptions Options()
{
    ::opensovd::ReaderOptions options;
    options.entity = "test";
    options.id = "value";
    options.name = "Value";
    return options;
}

TEST(ReadDidBridge, CompletesFutureAndEscapesJson)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__uds_data_bridge__read_handlers, comp_req__uds_data_bridge__utf8_data");
    RecordProperty("Description", "Check that a deferred handler result is encoded as a JSON string.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    opensovd_registry registry;
    auto handler = std::make_shared<DeferredReader>();
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
    auto request = Start(registry.readers.at(0));
    ASSERT_TRUE(handler->Wait());
    EXPECT_EQ(handler->received_metadata.session, score::mw::diag::uds::DiagnosticSession::Default);
    EXPECT_FALSE(handler->received_metadata.security_level.has_value());
    EXPECT_EQ(handler->received_metadata.addressing, score::mw::diag::uds::AddressingMode::Physical);
    ASSERT_TRUE(
        handler->promise
            .SetValue(Result<ByteVector>{ByteVector{
                std::byte{0x22}, std::byte{0x5c}, std::byte{0x0a}, std::byte{0x00}, std::byte{0xc3}, std::byte{0xa9}}})
            .has_value());
    ASSERT_TRUE(request.result->Wait());
    EXPECT_EQ(request.result->status, OPENSOVD_READ_OK);
    EXPECT_EQ(request.result->json, std::string("{\"value\":\"\\\"\\\\\\u000a\\u0000\xc3\xa9\"}"));
    EXPECT_FALSE(handler->received_token.stop_requested());
}

TEST(ReadDidBridge, CancellationStopsHandler)
{
    RecordProperty("PartiallyVerifies", "comp_req__uds_data_bridge__read_timeout");
    RecordProperty("Description", "Check that cancelling a pending read requests the handler to stop.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    opensovd_registry registry;
    auto handler = std::make_shared<DeferredReader>();
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
    auto request = Start(registry.readers.at(0));
    ASSERT_TRUE(handler->Wait());
    registry.readers.at(0).cancel(registry.readers.at(0).context, request.id);
    ASSERT_TRUE(request.result->Wait());
    EXPECT_EQ(request.result->status, OPENSOVD_READ_CANCELLED);
    EXPECT_TRUE(handler->received_token.stop_requested());
}

TEST(ReadDidBridge, NegativeResponseCodesKeepTheirMeaning)
{
    RecordProperty("PartiallyVerifies", "comp_req__uds_data_bridge__nrc_errors");
    RecordProperty("Description", "Check that out-of-range and other NRCs retain their distinct meanings.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    for (const auto nrc : {NegativeResponseCode::RequestOutOfRange, NegativeResponseCode::SecurityAccessDenied})
    {
        opensovd_registry registry;
        auto handler = std::make_shared<ImmediateReader>(nrc);
        ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
        auto request = Start(registry.readers.at(0));
        ASSERT_TRUE(request.result->Wait());
        if (nrc == NegativeResponseCode::RequestOutOfRange)
        {
            EXPECT_EQ(request.result->status, OPENSOVD_READ_NOT_FOUND);
        }
        else
        {
            EXPECT_EQ(request.result->status, OPENSOVD_READ_ERROR);
            EXPECT_EQ(request.result->code, 0x33U);
        }
    }
}

TEST(ReadDidBridge, AdmissionIsSharedAcrossRegistrations)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__uds_data_bridge__read_admission, comp_req__uds_data_bridge__non_blocking_reads");
    RecordProperty("Description", "Check that registrations of one handler share their bounded admission.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    opensovd_registry registry;
    auto handler = std::make_shared<GatedReader>();
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
    std::vector<Started> requests;
    for (std::size_t index = 0U; index < 8U; ++index)
    {
        requests.push_back(Start(registry.readers.at(0)));
    }
    ASSERT_TRUE(handler->Wait());
    auto ninth = Start(registry.readers.at(1));
    ASSERT_TRUE(ninth.result->Wait());
    EXPECT_EQ(ninth.result->status, OPENSOVD_READ_BUSY);
    for (auto& request : requests)
    {
        registry.readers.at(0).cancel(registry.readers.at(0).context, request.id);
    }
    handler->Open();
    for (auto& request : requests)
    {
        ASSERT_TRUE(request.result->Wait());
        EXPECT_EQ(request.result->status, OPENSOVD_READ_CANCELLED);
    }
    EXPECT_EQ(handler->Invocations(), 1U);
}

TEST(ReadDidBridge, CompletedReadsReleaseAdmission)
{
    RecordProperty("PartiallyVerifies", "comp_req__uds_data_bridge__read_admission");
    RecordProperty("Description", "Check that completed reads release their handler admission slots.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    opensovd_registry registry;
    ASSERT_EQ(score_diag_register_demo(&registry, 0U), OPENSOVD_OK);
    for (std::size_t index = 0U; index < 9U; ++index)
    {
        auto request = Start(registry.readers.at(0));
        ASSERT_TRUE(request.result->Wait());
        EXPECT_EQ(request.result->status, OPENSOVD_READ_OK);
    }
}

TEST(ReadDidBridge, ConfiguredAdmissionAppliesToAllRegistrations)
{
    RecordProperty("PartiallyVerifies", "comp_req__uds_data_bridge__read_admission");
    RecordProperty("Description", "Check that a configured limit is enforced across registrations of one handler.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    opensovd_registry registry;
    auto handler = std::make_shared<GatedReader>();
    auto options = Options();
    options.max_pending = 1U;
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, options, handler), OPENSOVD_OK);
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, options, handler), OPENSOVD_OK);
    auto first = Start(registry.readers.at(0));
    ASSERT_TRUE(handler->Wait());
    auto second = Start(registry.readers.at(1));
    ASSERT_TRUE(second.result->Wait());
    EXPECT_EQ(second.result->status, OPENSOVD_READ_BUSY);
    options.max_pending = 2U;
    EXPECT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, options, handler),
              OPENSOVD_INVALID_ARGUMENT);
    registry.readers.at(0).cancel(registry.readers.at(0).context, first.id);
    handler->Open();
    ASSERT_TRUE(first.result->Wait());
    EXPECT_EQ(first.result->status, OPENSOVD_READ_CANCELLED);
}

TEST(ReadDidBridge, HandlerExceptionFailsTheRead)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__uds_data_bridge__read_handlers, comp_req__uds_data_bridge__read_admission");
    RecordProperty("Description", "Check that handler exceptions fail reads without retaining admission slots.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "error-guessing");
    opensovd_registry registry;
    auto handler = std::make_shared<ThrowingReader>();
    ASSERT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), handler), OPENSOVD_OK);
    for (std::size_t index = 0U; index < 9U; ++index)
    {
        auto request = Start(registry.readers.at(0));
        ASSERT_TRUE(request.result->Wait());
        EXPECT_EQ(request.result->status, OPENSOVD_READ_FAILED);
    }
}

TEST(ReadDidBridge, RejectsInvalidRegistration)
{
    RecordProperty("PartiallyVerifies", "comp_req__uds_data_bridge__read_handlers");
    RecordProperty("Description", "Check that registration rejects a null registry or handler.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");
    opensovd_registry registry;
    auto handler = std::make_shared<DeferredReader>();
    EXPECT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(nullptr, Options(), handler),
              OPENSOVD_INVALID_ARGUMENT);
    EXPECT_EQ(score::opensovd::bridge::RegisterReadDataByIdentifier(&registry, Options(), {}),
              OPENSOVD_INVALID_ARGUMENT);
}
}  // namespace
