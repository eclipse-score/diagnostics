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

#ifndef SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_MOCK_H
#define SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_MOCK_H

#include "score/mw/diag/uds/service_validation.h"

#include <gmock/gmock.h>

namespace score::mw::diag::uds::test
{

class AsyncServiceValidationMock : public AsyncServiceValidation
{
  public:
    MOCK_METHOD((Future<score::Result<void>>),
                ValidateIncomingRequestAsynchronously,
                (ByteView, const MetaData&, score::cpp::stop_token),
                (override));
    MOCK_METHOD((Future<score::Result<void>>),
                ConfirmCompletedRequestAsynchronously,
                (RequestCompletionStatus, const MetaData&, score::cpp::stop_token),
                (override));
};

class ServiceValidationMock : public ServiceValidation
{
  public:
    MOCK_METHOD((score::Result<void>), ValidateIncomingRequest, (ByteView, const MetaData&), (override));
    MOCK_METHOD((score::Result<void>), ConfirmCompletedRequest, (RequestCompletionStatus, const MetaData&), (override));
};

}  // namespace score::mw::diag::uds::test

#endif  // SCORE_MW_DIAG_UDS_SERVICE_VALIDATION_MOCK_H
