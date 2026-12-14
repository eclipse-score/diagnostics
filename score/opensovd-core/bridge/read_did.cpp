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

#include <atomic>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

namespace
{
using score::mw::diag::ByteVector;
using score::mw::diag::Future;
using score::mw::diag::uds::MetaData;
using score::mw::diag::uds::NegativeResponseCode;
using score::mw::diag::uds::ReadDataByIdentifier;
using score::mw::diag::uds::Result;

struct HandlerState
{
    std::shared_ptr<ReadDataByIdentifier> handler;
    std::mutex dispatch_mutex;
    std::atomic<std::size_t> active{0U};
    std::size_t limit{8U};
};

class Admission
{
  public:
    explicit Admission(std::shared_ptr<HandlerState> state) : state_{std::move(state)} {}
    Admission(Admission&& other) noexcept : state_{std::move(other.state_)} {}
    Admission(const Admission&) = delete;
    Admission& operator=(const Admission&) = delete;
    Admission& operator=(Admission&&) = delete;
    ~Admission()
    {
        Release();
    }
    void Release()
    {
        if (state_)
        {
            score::cpp::ignore = state_->active.fetch_sub(1U);
            state_.reset();
        }
    }

  private:
    std::shared_ptr<HandlerState> state_;
};

struct Pending
{
    score::cpp::stop_source stop;
};

// # req-Id: comp_req__uds_data_bridge__utf8_data
std::string JsonValue(const ByteVector& bytes)
{
    constexpr char hex[] = "0123456789abcdef";
    std::string json = "{\"value\":\"";
    for (const auto byte : bytes)
    {
        const auto ch = std::to_integer<unsigned char>(byte);
        if (ch == '"' || ch == '\\')
        {
            json.push_back('\\');
            json.push_back(static_cast<char>(ch));
        }
        else if (ch < 0x20U)
        {
            json += "\\u00";
            json.push_back(hex[ch >> 4U]);
            json.push_back(hex[ch & 0x0fU]);
        }
        else
        {
            json.push_back(static_cast<char>(ch));
        }
    }
    json += "\"}";
    return json;
}

class DidReader final : public ::opensovd::DataReader, public std::enable_shared_from_this<DidReader>
{
  public:
    explicit DidReader(std::shared_ptr<HandlerState> handler) : handler_{std::move(handler)} {}

    // # req-Id: comp_req__uds_data_bridge__read_admission, comp_req__uds_data_bridge__non_blocking_reads
    void Read(::opensovd::ReadRequest request) override
    {
        if (handler_->active.fetch_add(1U) >= handler_->limit)
        {
            score::cpp::ignore = handler_->active.fetch_sub(1U);
            request.Fail(::opensovd::ReadStatus::kBusy);
            return;
        }
        Admission admission{handler_};
        const auto id = request.Id();
        try
        {
            auto pending = std::make_shared<Pending>();
            {
                std::lock_guard<std::mutex> guard{mutex_};
                requests_.emplace(id, pending);
            }
            auto self = shared_from_this();
            std::thread([self, pending, id, request = std::move(request), admission = std::move(admission)]() mutable {
                self->CompleteRead(id, pending, std::move(request), admission);
            }).detach();
        }
        // This callback is entered through Core's C ABI; allocation and thread failures must not escape it.
        catch (...)
        {
            Erase(id);
            request.Fail(::opensovd::ReadStatus::kFailed);
        }
    }

    // # req-Id: comp_req__uds_data_bridge__read_timeout
    void Cancel(const void* id) noexcept override
    {
        std::shared_ptr<Pending> pending;
        {
            std::lock_guard<std::mutex> guard{mutex_};
            const auto entry = requests_.find(id);
            if (entry != requests_.end())
            {
                pending = entry->second;
            }
        }
        if (pending)
        {
            score::cpp::ignore = pending->stop.request_stop();
        }
    }

  private:
    void Erase(const void* id)
    {
        std::lock_guard<std::mutex> guard{mutex_};
        requests_.erase(id);
    }

    // # req-Id: comp_req__uds_data_bridge__read_handlers, comp_req__uds_data_bridge__nrc_errors
    void CompleteRead(const void* id,
                      const std::shared_ptr<Pending>& pending,
                      ::opensovd::ReadRequest request,
                      Admission& admission)
    {
        auto status = ::opensovd::ReadStatus::kFailed;
        std::uint32_t code = 0U;
        std::optional<std::string> value;
        try
        {
            std::optional<Future<Result<ByteVector>>> future;
            {
                std::lock_guard<std::mutex> guard{handler_->dispatch_mutex};
                if (!pending->stop.stop_requested())
                {
                    future.emplace(handler_->handler->Read(MetaData{}, pending->stop.get_token()));
                }
            }
            if (!future.has_value())
            {
                status = ::opensovd::ReadStatus::kCancelled;
            }
            else
            {
                auto result = future->Get(pending->stop.get_token());
                if (pending->stop.stop_requested())
                {
                    status = ::opensovd::ReadStatus::kCancelled;
                }
                else if (result.has_value() && result.value().has_value())
                {
                    value = JsonValue(result.value().value());
                    status = ::opensovd::ReadStatus::kOk;
                }
                else if (result.has_value())
                {
                    const auto nrc = score::mw::diag::uds::ToNegativeResponseCode(result.value().error());
                    if (nrc.has_value())
                    {
                        code = static_cast<std::uint8_t>(nrc.value());
                        status = nrc.value() == NegativeResponseCode::RequestOutOfRange
                                     ? ::opensovd::ReadStatus::kNotFound
                                     : ::opensovd::ReadStatus::kError;
                    }
                }
            }
        }
        // The detached worker is the last exception boundary for handler code.
        catch (...)
        {
            status = ::opensovd::ReadStatus::kFailed;
        }
        Erase(id);
        admission.Release();
        if (status == ::opensovd::ReadStatus::kOk)
        {
            request.Complete(*value);
        }
        else
        {
            request.Fail(status, code);
        }
    }

    std::shared_ptr<HandlerState> handler_;
    std::mutex mutex_;
    std::map<const void*, std::shared_ptr<Pending>> requests_;
};

class DemoReader final : public ReadDataByIdentifier
{
  public:
    explicit DemoReader(std::uint8_t nrc) : nrc_{nrc} {}

    Future<Result<ByteVector>> Read(const MetaData&, score::cpp::stop_token) override
    {
        if (nrc_ != 0U)
        {
            return score::mw::diag::WrapAsFuture(
                Result<ByteVector>{score::MakeUnexpected(static_cast<NegativeResponseCode>(nrc_))});
        }
        return score::mw::diag::WrapAsFuture(Result<ByteVector>{
            ByteVector{std::byte{0x31}, std::byte{0x2e}, std::byte{0x30}, std::byte{0x2e}, std::byte{0x30}}});
    }

  private:
    std::uint8_t nrc_;
};
}  // namespace

namespace score::opensovd::bridge
{
opensovd_status RegisterReadDataByIdentifier(opensovd_registry* registry,
                                             const ::opensovd::ReaderOptions& options,
                                             std::shared_ptr<ReadDataByIdentifier> handler)
{
    if (registry == nullptr || !handler || options.max_pending == 0U)
    {
        return OPENSOVD_INVALID_ARGUMENT;
    }
    static std::mutex registry_mutex;
    static std::map<ReadDataByIdentifier*, std::weak_ptr<HandlerState>> registry_states;
    std::shared_ptr<HandlerState> state;
    {
        std::lock_guard<std::mutex> guard{registry_mutex};
        for (auto it = registry_states.begin(); it != registry_states.end();)
        {
            it = it->second.expired() ? registry_states.erase(it) : std::next(it);
        }
        auto& entry = registry_states[handler.get()];
        state = entry.lock();
        if (!state)
        {
            state = std::make_shared<HandlerState>();
            state->handler = std::move(handler);
            state->limit = options.max_pending;
            entry = state;
        }
        else if (state->limit != options.max_pending)
        {
            return OPENSOVD_INVALID_ARGUMENT;
        }
    }
    return ::opensovd::Register(registry, options, std::make_shared<DidReader>(std::move(state)));
}
}  // namespace score::opensovd::bridge

extern "C" opensovd_status score_diag_register_demo(opensovd_registry* registry, std::uint8_t nrc) noexcept
{
    try
    {
        ::opensovd::ReaderOptions options;
        options.entity = "score-diagnostics";
        options.id = "application.version";
        options.name = "Application Version";
        options.category = "identData";
        options.timeout_ms = 2000U;
        return score::opensovd::bridge::RegisterReadDataByIdentifier(
            registry, options, std::make_shared<DemoReader>(nrc));
    }
    // Allocation failures must not cross the C ABI.
    catch (...)
    {
        return OPENSOVD_INVALID_ARGUMENT;
    }
}
