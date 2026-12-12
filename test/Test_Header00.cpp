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
#include <jau/font/typecast2/cff/cfffont.hpp>
#include <jau/font/typecast2/cff/charset.hpp>
#include <jau/font/typecast2/cff/charstring.hpp>
#include <jau/font/typecast2/cff/dict.hpp>
#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/cff/nameidx.hpp>
#include <jau/font/typecast2/cff/stdstrings.hpp>
#include <jau/font/typecast2/cff/stringidx.hpp>
#include <jau/font/typecast2/cff/t2interpreter.hpp>
#include <jau/font/typecast2/cff/t2mnemonic.hpp>
#include <jau/font/typecast2/cff/topdictidx.hpp>
#include <jau/font/typecast2/misc/fixed.hpp>
#include <jau/font/typecast2/misc/fixed2_14.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/point.hpp>
#include <jau/font/typecast2/ot/table/base.hpp>
#include <jau/font/typecast2/ot/table/cff.hpp>
#include <jau/font/typecast2/ot/table/classdef.hpp>
#include <jau/font/typecast2/ot/table/cmap.hpp>
#include <jau/font/typecast2/ot/table/colr.hpp>
#include <jau/font/typecast2/ot/table/coverage.hpp>
#include <jau/font/typecast2/ot/table/cpal.hpp>
#include <jau/font/typecast2/ot/table/cvt.hpp>
#include <jau/font/typecast2/ot/table/device.hpp>
#include <jau/font/typecast2/ot/table/dsig.hpp>
#include <jau/font/typecast2/ot/table/feature.hpp>
#include <jau/font/typecast2/ot/table/fpgm.hpp>
#include <jau/font/typecast2/ot/table/gasp.hpp>
#include <jau/font/typecast2/ot/table/gdef.hpp>
#include <jau/font/typecast2/ot/table/glyf.hpp>
#include <jau/font/typecast2/ot/table/glyfcompdesc.hpp>
#include <jau/font/typecast2/ot/table/glyfcompdesccomp.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc2.hpp>
#include <jau/font/typecast2/ot/table/glyfsimpledesc.hpp>
#include <jau/font/typecast2/ot/table/gpos.hpp>
#include <jau/font/typecast2/ot/table/gsub.hpp>
#include <jau/font/typecast2/ot/table/hdmx.hpp>
#include <jau/font/typecast2/ot/table/head.hpp>
#include <jau/font/typecast2/ot/table/hhea.hpp>
#include <jau/font/typecast2/ot/table/hmtx.hpp>
#include <jau/font/typecast2/ot/table/id.hpp>
#include <jau/font/typecast2/ot/table/kern.hpp>
#include <jau/font/typecast2/ot/table/langsys.hpp>
#include <jau/font/typecast2/ot/table/ligature.hpp>
#include <jau/font/typecast2/ot/table/loca.hpp>
#include <jau/font/typecast2/ot/table/lookup.hpp>
#include <jau/font/typecast2/ot/table/lookupsub.hpp>
#include <jau/font/typecast2/ot/table/ltsh.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/name.hpp>
#include <jau/font/typecast2/ot/table/os2.hpp>
#include <jau/font/typecast2/ot/table/panose.hpp>
#include <jau/font/typecast2/ot/table/pclt.hpp>
#include <jau/font/typecast2/ot/table/post.hpp>
#include <jau/font/typecast2/ot/table/prep.hpp>
#include <jau/font/typecast2/ot/table/program.hpp>
#include <jau/font/typecast2/ot/table/range.hpp>
#include <jau/font/typecast2/ot/table/sbix.hpp>
#include <jau/font/typecast2/ot/table/script.hpp>
#include <jau/font/typecast2/ot/table/signature.hpp>
#include <jau/font/typecast2/ot/table/singlesubst.hpp>
#include <jau/font/typecast2/ot/table/svg.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/tabledir.hpp>
#include <jau/font/typecast2/ot/table/ttcheader.hpp>
#include <jau/font/typecast2/ot/table/vdmx.hpp>
#include <jau/font/typecast2/ot/table/vhea.hpp>
#include <jau/font/typecast2/ot/table/vmtx.hpp>
#include <jau/font/typecast2/ot/otfont.hpp>
#include <jau/font/typecast2/ot/ttfont.hpp>

#include <jau/font/typecast2/metrics.hpp>
#include <jau/font/typecast2/glyph.hpp>
#include <jau/font/typecast2/font.hpp>

using namespace jau::util;

TEST_CASE( "Typecast Header Compilation Test 00", "[header][compile]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(true == jau::font::typecast2::VERSION.hasMajor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasMinor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasSub());
    REQUIRE(true == jau::font::typecast2::VERSION.hasString());
}

