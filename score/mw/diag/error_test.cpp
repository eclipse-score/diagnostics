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

/// @file error_test.cpp
/// @brief Unit tests for score/mw/diag/error.h & .cpp

#include "score/mw/diag/error.h"

#include <gtest/gtest.h>

namespace score::mw::diag::test
{

TEST(BuilderErrorCodeTest, MakeErrorCarriesCodeMessageAndUserMessage)
{
    const auto error = MakeError(BuilderErrorCode::kInvalidArgument, "context");

    EXPECT_EQ(ToBuilderErrorCode(*error), BuilderErrorCode::kInvalidArgument);
    EXPECT_EQ(error.Message(), "Invalid argument");
    EXPECT_EQ(error.UserMessage(), "context");
}

TEST(BuilderErrorCodeTest, UnknownCodeMapsToBuildFailed)
{
    EXPECT_EQ(ToBuilderErrorCode(4), BuilderErrorCode::kBuildFailed);
    EXPECT_EQ(ToBuilderErrorCode(99), BuilderErrorCode::kBuildFailed);
    EXPECT_EQ(MakeError(static_cast<BuilderErrorCode>(99)).Message(), "Build failed");
}

}  // namespace score::mw::diag::test
