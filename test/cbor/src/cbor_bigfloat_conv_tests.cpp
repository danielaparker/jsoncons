// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h"
#endif

#include <jsoncons_ext/cbor/detail/cbor_bigfloat_conv.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <jsoncons/utility/bigdec.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <iostream>
#include <catch/catch.hpp>

namespace cbor = jsoncons::cbor;


TEST_CASE("cbor_bigfloat_conv tests")
{
    SECTION("test 1")
    {
        //std::vector<uint8_t> data = {
        //    0xc5, // Tag 5 (bigfloat)
        //    0x82, // Array of 2 elements
        //    0x00, // Exponent: 0
        //    0x05  // Mantissa: 5
        //};    
        std::int64_t exponent = 0;
        jsoncons::bigint mantissa(5);
        jsoncons::bigdec value;
        std::error_code ec;
        cbor::detail::from_cbor_bigfloat(mantissa, exponent, value, 34, ec);

        CHECK("5" == to_string(value));
    }
}
