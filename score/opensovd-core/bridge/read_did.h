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
#ifndef SCORE_OPENSOVD_CORE_BRIDGE_READ_DID_H
#define SCORE_OPENSOVD_CORE_BRIDGE_READ_DID_H

#include "opensovd.hpp"
#include "score/mw/diag/uds/read_data_by_identifier.h"

#include <memory>

namespace score::opensovd::bridge
{
opensovd_status RegisterReadDataByIdentifier(opensovd_registry* registry,
                                             const ::opensovd::ReaderOptions& options,
                                             std::shared_ptr<score::mw::diag::uds::ReadDataByIdentifier> handler);
}

extern "C" opensovd_status score_diag_register_demo(opensovd_registry* registry, std::uint8_t nrc) noexcept;

#endif
