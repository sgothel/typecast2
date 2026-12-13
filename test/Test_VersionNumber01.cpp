/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */

#include <cassert>
#include <cstring>
#include <iostream>

#include <jau/test/catch2_ext.hpp>

#include <jau/font/typecast2/Version.hpp>
#include <jau/util/VersionNumber.hpp>

using namespace jau::util;

TEST_CASE( "VersionNumber Test 00", "[version][util]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(true == jau::font::typecast2::VERSION.hasMajor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasMinor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasSub());
    REQUIRE(true == jau::font::typecast2::VERSION.hasString());
}

