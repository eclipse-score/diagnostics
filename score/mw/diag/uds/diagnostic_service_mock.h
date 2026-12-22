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

/// @file diagnostic_service_mock.h
/// @brief GMock implementation of score::mw::diag::uds::DiagnosticService.

#ifndef SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_MOCK_H
#define SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_MOCK_H

#include "score/mw/diag/uds/diagnostic_service.h"

#include <gmock/gmock.h>

namespace score::mw::diag::uds::test
{

class DiagnosticServiceMock : public DiagnosticService
{
  public:
    MOCK_METHOD((score::Result<void>), StartService, (), (override));
    MOCK_METHOD(void, StopService, (), (override, noexcept));
};

}  // namespace score::mw::diag::uds::test

#endif  // SCORE_MW_DIAG_UDS_DIAGNOSTIC_SERVICE_MOCK_H
