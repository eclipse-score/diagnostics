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

TEST(ErrorCodeTest, MakeErrorCarriesCodeMessageAndUserMessage)
{
    const auto error = MakeError(ErrorCode::kInvalidArgument, "context");

    EXPECT_EQ(ToErrorCode(*error), ErrorCode::kInvalidArgument);
    EXPECT_EQ(error.Message(), "Invalid argument");
    EXPECT_EQ(error.UserMessage(), "context");
}

TEST(ErrorCodeTest, UnknownCodeMapsToGenericError)
{
    EXPECT_EQ(ToErrorCode(4), ErrorCode::kGenericError);
    EXPECT_EQ(ToErrorCode(99), ErrorCode::kGenericError);
    EXPECT_EQ(MakeError(static_cast<ErrorCode>(99)).Message(), "Generic error!");
}

}  // namespace score::mw::diag::test
