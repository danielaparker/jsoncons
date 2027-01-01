// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <jsoncons/utility/bigdec.hpp>
#include <jsoncons/utility/bigfloat_conv.hpp>
#include <iostream>
#include <vector>
#include <string>

namespace cbor = jsoncons::cbor;

int date_time_string_tag_example()
{
    // 55799(0("2026-12-22T12:00:00Z"))
    const std::vector<uint8_t> data = {
        0xD9, 0xD9, 0xF7, // Tag 55799 (self-described CBOR)
        0xC0,             // Tag 0 (date/time string)
        0x74,             // Text string, length 20
        '2', '0', '2', '6', '-', '1', '2', '-', '2', '2',
        'T', '1', '2', ':', '0', '0', ':', '0', '0', 'Z'
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }

    auto item = *item_result;

    if (item.reverse_tags().front() == cbor::cbor_tag::date_time_string)
    {
        auto str_result = item.get_string();
        if (!str_result)
        {
            std::cout << str_result.error().message() << "\n";
            return 1;
        }

        std::cout << "Date/time string: " << *str_result << "\n";
    }

    return 0;
}

int uri_string_tag_example()
{
    // 32((_ "https://", "example.com"))
    const std::vector<uint8_t> data = {
        0xD8, 0x20, // Tag 32 (URI)
        0x7F,       // Indefinite-length text string
        0x68,       // Text string, length 8
        'h', 't', 't', 'p', 's', ':', '/', '/',
        0x6B,       // Text string, length 11
        'e', 'x', 'a', 'm', 'p', 'l', 'e', '.', 'c', 'o', 'm',
        0xFF        // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }

    auto item = *item_result;

    if (item.reverse_tags().front() == cbor::cbor_tag::uri)
    {
        std::string s;
        auto result = item.copy_string(s);
        if (!result)
        {
            std::cout << result.error().message() << "\n";
            return 1;
        }

        std::cout << "URI: " << s << "\n";
    }

    return 0;
}

int read_options_example()
{
    const std::vector<uint8_t> data = {
        0x63,             // CBOR text string, length 3
        0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
    };

    // (1) UTF-8 validation enabled (default)
    auto result1 = cbor::ondemand::read_item(data);
    if (!result1)
    {
        std::cout << "(1) " << result1.error().message() << "\n";
    }

    // (2) UTF-8 validation disabled
    auto result2 = cbor::ondemand::read_item(data,
        cbor::ondemand::read_options{}.validate_utf8(false));
    if (!result2)
    {
        std::cout << "(2) " << result2.error().message() << "\n";
        return 1;
    }

    auto item = *result2;
    auto str_result = item.get_string();
    if (!str_result)
    {
        std::cout << "(2) " << str_result.error().message() << "\n";
        return 1;
    }    
    std::cout << "(2) " << jsoncons::byte_string_view(*str_result) << "\n";

    return 0;
}

int first_example()
{
    const std::vector<uint8_t> data = {
        0x87,                         // Array with 7 elements

        // Unsigned integer: 42
        0x18, 0x2A,

        // Negative integer: -42
        0x38, 0x29,

        // Byte string with tag 22
        0xD6, 0x43, 0x01, 0x02, 0x03,

        // Date/time string with tag 0
        0xC0, 0x74,
        '2', '0', '2', '6', '-', '1', '2', '-', '2', '1',
        'T', '1', '2', ':', '0', '0', ':', '0', '0', 'Z',

        // Double-precision floating-point value: 3.125
        0xFB, 0x40, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Boolean: true
        0xF5,

        // Array containing [1, 2, 3]
        0x83, 0x01, 0x02, 0x03
    };

    auto item_result = cbor::ondemand::read_item(
        jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << "error " << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    for (const auto child : item.children())
    {
        std::cout << diagnostic_notation(child) << "\n";
    }
    return 0;
}

int cbor_ondemand_example()
{
    // {"id": 42, "scores": [1, 2]}
    const std::vector<uint8_t> data = {
        0xa2,
        0x62, 'i', 'd', 0x18, 0x2a,
        0x66, 's', 'c', 'o', 'r', 'e', 's', 0x82, 0x01, 0x02
    };

    auto item_result = cbor::ondemand::read_item(
        jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << "error " << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    bool is_key = true;
    jsoncons::string_view key;
    for (const auto child : item.children())
    {
        if (is_key)
        {
            auto result = child.get_string();
            if (!result)
            {
                std::cout << result.error().message() << "\n";
                return 1;
            }
            key = *result;
        }
        else if (child.is_array())
        {
            std::cout << key << ":";
            for (const auto element : child.children())
            {
                auto result = element.get_uint64();
                if (!result)
                {
                    std::cout << result.error().message() << "\n";
                    return 1;
                }
                std::cout << " " << *result;
            }
            std::cout << "\n";
        }
        else
        {
            auto result = child.get_uint64();
            if (!result)
            {
                std::cout << result.error().message() << "\n";
                return 1;
            }
            std::cout << key << ": " << *result << "\n";
        }
        is_key = !is_key;
    }
    return 0;
}

int indefinite_length_byte_string()
{
    std::vector<uint8_t> data = {
        0x5F,                   // Start indefinite-length byte string
        0x42, 0x01, 0x02,       // Chunk 1: 2 bytes
        0x43, 0x03, 0x04, 0x05, // Chunk 2: 3 bytes
        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    // An indefinite-length byte string cannot be accessed 
    // through a zero-copy view.
    if (auto bstr_result = item.get_byte_string(); bstr_result)
    {
        std::cout << "(1) " << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << "(1) " << bstr_result.error().message() << "\n";
    }
    std::cout << "\n";

    // copy_byte_string concatenates the chunks.
    std::vector<uint8_t> buf;
    if (auto bstr_result = item.copy_byte_string(buf); bstr_result)
    {
        std::cout << "(2) " << jsoncons::byte_string_view(buf) << "\n";
    }
    else
    {
        std::cout << "(2) " << bstr_result.error().message() << "\n";
    }
    return 0;
}

int get_definite_length_string()
{
    std::vector<uint8_t> data = {
        0x78, 0x3C,                         // Text string, 60 bytes
        0x57, 0x69, 0x74, 0x68, 0x6F, 0x75,
        0x74, 0x20,                         
        0x6D, 0x75, 0x73, 0x69, 0x63, 0x2C,
        0x20,                               
        0x6C, 0x69, 0x66, 0x65, 0x20,       
        0x77, 0x6F, 0x75, 0x6C, 0x64, 0x20, 
        0x62, 0x65, 0x20,                   
        0x61, 0x20,                         
        0x6D, 0x69, 0x73, 0x74, 0x61, 0x6B,
        0x65,                               
        0x20, 0x2D, 0x20,                   
        0x46, 0x72, 0x69, 0x65, 0x64, 0x72,
        0x69, 0x63, 0x68, 0x20,             
        0x4E, 0x69, 0x65, 0x74, 0x7A, 0x73,
        0x63, 0x68, 0x65                    
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    if (auto str_result = item.get_string(); str_result)
    {
        std::cout << *str_result << "\n";
    }
    else
    {
        std::cout << str_result.error().message() << "\n";
    }
    return 0;
}

int get_definite_length_byte_string()
{
    std::vector<uint8_t> data = {
        0x45,                         // Byte string, length 5
        0x01, 0x02, 0x03, 0x04, 0x05  // Byte string contents
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    if (auto bstr_result = item.get_byte_string(); bstr_result)
    {
        std::cout << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << bstr_result.error().message() << "\n";
    }
    return 0;
}

int definite_length_string_invalid_utf8()
{
    std::vector<uint8_t> data = {
        0x63,             // CBOR text string, length 3
        0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    return 0;
}

int indefinite_length_string_invalid_utf8()
{
    std::vector<uint8_t> data = {
        0x7F,             // Indefinite-length CBOR text string
        0x62, 0x61, 0xC3, // Chunk 1: 'a' + first byte of UTF-8 sequence
        0x62, 0xA9, 0x62, // Chunk 2: second byte of UTF-8 sequence + 'b'
        0xFF              // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    return 0;
}

int copy_indefinite_length_string()
{
    std::vector<uint8_t> data = {
        0x7F,                               // Start indefinite-length text string

        0x65,                               // Chunk 1: length 5
        0x48, 0x65, 0x6C, 0x6C, 0x6F,       // "Hello"

        0x61,                               // Chunk 2: length 1
        0x20,                               // " "

        0x65,                               // Chunk 3: length 5
        0x57, 0x6F, 0x72, 0x6C, 0x64,       // "World"

        0xFF                                // Break marker
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.major_type() == cbor::cbor_major_type::text_string);
    assert(item.indefinite());
    std::string buf;
    if (auto str_result = item.copy_string(buf); str_result)
    {
        std::cout << buf << "\n";
    }
    else
    {
        std::cout << str_result.error().message() << "\n";
    }
    return 0;
}

int retrieve_entry_by_string_key()
{
    const std::vector<uint8_t> data = {
        0xA3,                         // Map with 3 key-value pairs
        0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
        0x01,                         // Value: 1
        0x63, 0x62, 0x61, 0x72,       // Key: "bar"
        0x02,                         // Value: 2
        0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
        0x03                          // Value: 3
    };

    auto item_result = cbor::ondemand::read_item(data);   
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();   

    if (auto result = map_view.at("bar"); result)
    {
        std::cout << "(1) " << diagnostic_notation(*result) << "\n";
    }
    else
    {
        std::cout << "(1) " << result.error().message() << "\n";
    }

    if (auto result = map_view.at("qux"); result)
    {
        std::cout << "(2) " << diagnostic_notation(*result) << "\n";
    }
    else
    {
        std::cout << "(2) " << result.error().message() << "\n";
    }
    return 0;
}

int retrieve_entry_by_unsigned_integer_key()
{
    const std::vector<uint8_t> data = {
        0xA3,       // Map with 3 key-value pairs
        0x01,       // Key: unsigned integer 1
        0x0A,       // Value: 10
        0x02,       // Key: unsigned integer 2
        0x14,       // Value: 20
        0x03,       // Key: unsigned integer 3
        0x18, 0x1E  // Value: 30
    };

    auto item_result = cbor::ondemand::read_item(data);   
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();

    if (auto result = map_view.at(1u); result)
    {
        std::cout << "(1) " << diagnostic_notation(*result) << "\n";
    }
    else
    {
        std::cout << "(1) " << result.error().message() << "\n";
    }

    if (auto result = map_view.at(4u); result)
    {
        std::cout << "(2) " << diagnostic_notation(*result) << "\n";
    }
    else
    {
        std::cout << "(2) " << result.error().message() << "\n";
    }
    return 0;
}

int indefinite_length_string_chunks()
{
    const std::vector<uint8_t> data = {
0x7f,                // Start indefinite-length text string (major type 3)
0x62, 'h', 'e',      // Text string chunk of length 2: "he"
0x63, 'l', 'l', 'o', // Text string chunk of length 3: "llo"
0xff                 // Break: end indefinite-length text string
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    for (cbor::ondemand::cbor_item chunk : item.children())
    {
        assert(chunk.type() == cbor::ondemand::cbor_type::text_string);
        assert(!chunk.indefinite());
        auto sv_result = chunk.get_string();
        std::cout << *sv_result << "\n";
    }

    return 0;
}

int array_children()
{
    const std::vector<uint8_t> data = {
0x83,                // Array of 3 elements (major type 4)
0x01,                // Unsigned integer: 1
0x82,                // Nested array of 2 elements (major type 4)
    0x02,            // Unsigned integer: 2
    0x03,            // Unsigned integer: 3
0x63, 'a', 'b', 'c'  // Text string of length 3: "abc"
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<cbor::ondemand::cbor_item> children;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        children.push_back(child);
    }
    assert(children.size() == 3);
    assert(children[0].major_type() == cbor::cbor_major_type::unsigned_integer);
    assert(children[0].type() == cbor::ondemand::cbor_type::unsigned_integer);
    assert(children[0].argument() == 1);
    assert(children[1].type() == cbor::ondemand::cbor_type::array);
    assert(children[1].encoded_bytes().data() == data.data() + 2);
    assert(children[1].encoded_bytes().size() == 3);
    assert(children[2].type() == cbor::ondemand::cbor_type::text_string);
    cbor::ondemand::access_result<jsoncons::string_view> r1;
    assert((r1 = children[2].get_string()));
    assert(*r1 == "abc");

    std::vector<uint64_t> nested;
    for (cbor::ondemand::cbor_item grandchild : children[1].children())
    {
        cbor::ondemand::access_result<uint64_t> r;
        assert((r = grandchild.get_uint64()));
        nested.push_back(*r);
    }
    assert(nested.size() == 2);
    assert(nested[0] == 2);
    assert(nested[1] == 3);

    return 0;
}

int definite_length_map_children()
{
    std::vector<uint8_t> data = {
0xa2,       // Map of 2 key-value pairs (major type 5)
0x01, 0x02, // Key: 1, Value: 2
0x03, 0x04  // Key: 3, Value: 4
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<uint64_t> values;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        auto result = child.get_uint64();
        assert(result);
        std::cout << *result << "\n";
    }

    return 0;
}

int indefinite_length_map_children()
{
    std::vector<uint8_t> data = {
0xbf,       // Start indefinite-length map (major type 5)
0x01, 0x02, // Key: 1, Value: 2
0x03, 0x04, // Key: 3, Value: 4
0xff        // Break: end indefinite-length map
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<uint64_t> values;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        auto result = child.get_uint64();
        assert(result);
        std::cout << *result << "\n";
    }

    return 0;
}

int retrieve_integer()
{
    const std::vector<uint8_t> data = {
        0x3B, // Major type 1: negative integer, 8-byte argument
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: -2^63 - 1 (-9223372036854775809)
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto int64_result = item.get_int64();
    if (!int64_result)
    {
        // Fails - ?9223372036854775809 is ouside the range of int64_t
        std::cout << "(1) " << int64_result.error().message() << "\n";
    }

    auto integer_result = item.get_full_integer();
    if (!integer_result)
    {
        std::cout << integer_result.error().message() << "\n";
        return 1;
    }

    std::cout << "(2) is_negative: " << (*integer_result).is_negative << ", argument: " << (*integer_result).argument << "\n";

    // Convert into your preferred big integer type
    jsoncons::bigint big((*integer_result).argument);
    if ((*integer_result).is_negative)
    {
        big = -1 - big;  // This is just how CBOR does it
    }

    std::cout << "(3) " << big << "\n";

    return 0;
}

int retrieve_bignum()
{
    const std::vector<uint8_t> data = {
        0xC2, // Tag 2: positive bignum
        0x49, // Byte string of 9 bytes
        0x01, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bignum_result = item.get_bignum();
    if (!bignum_result)
    {
        std::cout << bignum_result.error().message() << "\n";
        return 1;
    }

    // Convert into your preferred big integer type
    jsoncons::bigint big(false, (*bignum_result).argument);
    if ((*bignum_result).is_negative)
    {
        big = -1 - big;  // This is just how CBOR does it
    }

    std::cout << big << "\n";

    return 0;
}

int retrieve_bigdecimal()
{
    const std::vector<uint8_t> data = {
        0xC4, // Tag 4: decimal fraction
        0x82, // Array of 2 elements
        0x24, // Exponent: -5
        0xC3, // Tag 3: negative bignum
        0x4B, // Byte string of 11 bytes
        0x01, 0x05, 0x6E, 0x0F,
        0x36, 0xA6, 0x44, 0x3D,
        0xE2, 0xDF, 0x78
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigdecimal_result = item.get_decimal_fraction();
    if (!bigdecimal_result)
    {
        std::cout << bigdecimal_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigdecimal_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigdecimal_result).mantissa;

    // Convert into your preferred big decimal type

    jsoncons::bigdec big;
    if (auto integer_result = mantissa.get_full_integer(); integer_result)
    {
        auto integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        // jsoncons::bigdec constructor takes unscaled and scale arguments
        big = jsoncons::bigdec(n, -exponent);
    }
    else if (auto bignum_result = mantissa.get_bignum())
    {
        auto integer = *bignum_result;
        jsoncons::bigint n(false, integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        // jsoncons::bigdec constructor takes unscaled and scale arguments
        big = jsoncons::bigdec{std::move(n), -exponent};
    }

    std::cout << big << "\n";

    return 0;
}

int retrieve_bigdecimal_full_exp()
{
    std::vector<uint8_t> data = {
        0xc4, // Tag 4 (decimal fraction)
        0x82, // Array of 2 elements
        0x1b, // Major Type 0, 8-byte unsigned integer
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: 2^63
        0x01  // Mantissa: 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigdecimal_result = item.get_decimal_fraction_full_exp();
    if (!bigdecimal_result)
    {
        std::cout << bigdecimal_result.error().message() << "\n";
        return 1;
    }

    cbor::ondemand::cbor_item::full_integer exponent = (*bigdecimal_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigdecimal_result).mantissa;

    std::cout << std::boolalpha << "exponent is_negative: " << exponent.is_negative << ", argument: " << exponent.argument << "\n";
    std::cout << std::noboolalpha;

    return 0;
}

int retrieve_bigfloat()
{
    const std::vector<uint8_t> data = {
        0xC5, // Tag 5: bigfloat
        0x82, // Array of 2 elements
        0x22, // Exponent: -3
        0xC2, // Tag 2: positive bignum significand
        0x49, // Byte string of length 9
        0x01, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01 // Significand: 2^64 + 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigfloat_result = item.get_bigfloat();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigfloat_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigfloat_result).mantissa;

    // Convert into your preferred big number type

    jsoncons::bigdec big;
    if (auto integer_result = mantissa.get_full_integer(); integer_result)
    {
        auto integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        auto result = jsoncons::from_bigfloat(n, exponent, big, 34);
        assert(result);
    }
    else if (auto bignum_result = mantissa.get_bignum())
    {
        auto integer = *bignum_result;
        jsoncons::bigint n(false, integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        auto result = jsoncons::from_bigfloat(std::move(n), exponent, big, 34);
        assert(result);
    }

    std::cout << big << "\n";

    return 0;
}

int retrieve_bigfloat_full_exp()
{
    std::vector<uint8_t> data = {
        0xc5, // Tag 5 (bigfloat)
        0x82, // Array of 2 elements
        0x3b, // Major Type 1, 8-byte argument
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: -1 - 2^63
        0x01  // Mantissa: 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigfloat_result = item.get_bigfloat_full_exp();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    cbor::ondemand::cbor_item::full_integer exponent = (*bigfloat_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigfloat_result).mantissa;

    std::cout << std::boolalpha << "exponent is_negative: " << exponent.is_negative << ", argument: " << exponent.argument << "\n";
    std::cout << std::noboolalpha;

    return 0;
}

int find_by_string_key()
{
    const std::vector<uint8_t> data = {
        0xA3,                         // Map with 3 key-value pairs
        0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
        0x01,                         // Value: 1
        0x63, 0x62, 0x61, 0x72,       // Key: "bar"
        0x02,                         // Value: 2
        0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
        0x03                          // Value: 3
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();

    auto it = map_view.find("foo");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";


    it = map_view.find("bar");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";

    it = map_view.find("baz");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";

    return 0;
}

int find_by_string_key_with_hint()
{
    const std::vector<uint8_t> data = {
        0xA3,                         // Map with 3 key-value pairs
        0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
        0x01,                         // Value: 1
        0x63, 0x62, 0x61, 0x72,       // Key: "bar"
        0x02,                         // Value: 2
        0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
        0x03                          // Value: 3
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();

    auto it = map_view.find("foo");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";

    it = map_view.find(it, "bar");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";

    it = map_view.find(it, "baz");
    if (it == map_view.end())
    {
        return 1;
    }
    std::cout << diagnostic_notation((*it).first) << ": " << diagnostic_notation((*it).second) << "\n";

    return 0;
}

int copy_typed_array_of_double_big_endian()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x52,             // Tag 82: float64 big-endian
        0x5F,                   // Indefinite-length byte string

        0x4C,                   // Chunk 1: 12 bytes
        0x3F, 0xF8, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // First value: 1.5
        0xC0, 0x02, 0x00, 0x00, // Second value (first half)

        0x44,                   // Chunk 2: 4 bytes
        0x00, 0x00, 0x00, 0x00, // Second value (second half)

        0x48,                   // Chunk 3: 8 bytes
        0x40, 0x09, 0x21, 0xFB,
        0x54, 0x44, 0x2D, 0x18, // Third value: pi

        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::typed_array           );
    assert(cbor::typed_array_type::float64 == item.element_type());
    std::vector<double> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << std::setprecision(16) << val << "\n";
    }
    return 0;
}

int copy_typed_array_of_double_little_endian()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x56,             // Tag 86: float64 little-endian
        0x5F,                   // Indefinite-length byte string

        0x4C,                   // Chunk 1: 12 bytes
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xF8, 0x3F, // First value: 1.5
        0x00, 0x00, 0x00, 0x00, // Second value (first half)

        0x44,                   // Chunk 2: 4 bytes
        0x00, 0x00, 0x02, 0xC0, // Second value (second half)

        0x48,                   // Chunk 3: 8 bytes
        0x18, 0x2D, 0x44, 0x54,
        0xFB, 0x21, 0x09, 0x40, // Third value: pi

        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::typed_array           );
    assert(cbor::typed_array_type::float64 == item.element_type());
    std::vector<double> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << std::setprecision(16) << val << "\n";
    }
    return 0;
}

int copy_typed_array_of_double_type_mismatch()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x56,             // Tag 86: float64 little-endian
        0x5F,                   // Indefinite-length byte string

        0x4C,                   // Chunk 1: 12 bytes
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xF8, 0x3F, // First value: 1.5
        0x00, 0x00, 0x00, 0x00, // Second value (first half)

        0x44,                   // Chunk 2: 4 bytes
        0x00, 0x00, 0x02, 0xC0, // Second value (second half)

        0x48,                   // Chunk 3: 8 bytes
        0x18, 0x2D, 0x44, 0x54,
        0xFB, 0x21, 0x09, 0x40, // Third value: pi

        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::typed_array           );
    assert(item.element_type() == cbor::typed_array_type::float64);
    std::vector<float> vec;
    auto r = item.copy_typed_array(vec);
    if (!r)
    {
        std::cout << r.error().message() << "\n";
        return 1;
    }
    for (auto val : vec)
    {
        std::cout << std::setprecision(16) << val << "\n";
    }
    return 0;
}

int tag_40_row_major_storage()
{
    const std::vector<uint8_t> data = {
0xD8, 0x28,             // Tag 40: row-major
0x82,                   // Array of 2 elements
0x82, 0x02, 0x03,       // Dimensions [2, 3]
0xD8, 0x52,             // Tag 82: float64 BE
0x58, 0x30,             // Byte string: 48 bytes

0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::multi_dim_array);

    auto value_result = item.get_multi_array();
    assert(value_result);

    auto value = *value_result;

    assert(value.layout == cbor::array_layout::row_major);
    std::vector<uint64_t> shape;
    value.shape.copy_array(shape);
    std::vector<uint64_t> expected_shape = {
        2,  
        3   
    };
    assert(shape == expected_shape);

    assert(value.elements.is_typed_array());
    assert(value.elements.element_type() == cbor::typed_array_type::float64);
    std::vector<double> elements;
    value.elements.copy_typed_array(elements);

    for (std::size_t i = 0; i < elements.size(); ++i)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        std::cout << elements[i];
    }
    std::cout << "\n";
    return 0;
}

int tag_1040_column_major_storage()
{
    const std::vector<uint8_t> data = {
0xD9, 0x04, 0x10,       // Tag 1040: column-major
0x82,                   // Classical array of 2 elements
0x82, 0x02, 0x03,       // Dimensions [2, 3]
0xD8, 0x52,             // Tag 82: float64 BE
0x58, 0x30,             // Byte string: 48 bytes

0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::multi_dim_array);

    auto value_result = item.get_multi_array();
    assert(value_result);

    auto value = *value_result;

    assert(value.layout == cbor::array_layout::column_major);
    assert(cbor::typed_array_type::float64 == value.elements.element_type());
    std::vector<uint64_t> shape;
    value.shape.copy_array(shape);
    std::vector<uint64_t> expected_shape = {
        2,  
        3   
    };
    assert(shape == expected_shape);

    assert(value.elements.is_typed_array());
    assert(value.elements.element_type() == cbor::typed_array_type::float64);
    std::vector<double> elements;
    value.elements.copy_typed_array(elements);

    for (std::size_t i = 0; i < elements.size(); ++i)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        std::cout << elements[i];
    }
    std::cout << "\n";
    return 0;
}

int copy_array_of_mixed_floating_point()
{
    const std::vector<uint8_t> data = {
        0x86,                                           // array(6)
        0xf9, 0x3e, 0x00,                               // float16(1.5)
        0xfa, 0x40, 0x20, 0x00, 0x00,                   // float32(2.5)
        0xfb, 0x40, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // float64(3.5)
        0xf9, 0x44, 0x00,                               // float16(4.0)
        0xfa, 0x40, 0xb0, 0x00, 0x00,                   // float32(5.5)
        0xfb, 0x40, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // float64(6.25)
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<double> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << std::setprecision(8) << element << "\n";
    }
    return 0;
}

int copy_array_of_mixed_integers()
{
    const std::vector<uint8_t> data = {
        0x87, // Array of 7 elements

        // int16_t: 1000
        0x19, 0x03, 0xE8,

        // int16_t: -1000
        0x39, 0x03, 0xE7,

        // int32_t: 100000
        0x1A, 0x00, 0x01, 0x86, 0xA0,

        // int32_t: -100000
        0x3A, 0x00, 0x01, 0x86, 0x9F,

        // int64_t: 5000000000
        0x1B, 0x00, 0x00, 0x00, 0x01,
              0x2A, 0x05, 0xF2, 0x00,

        // int64_t: -5000000000
        0x3B, 0x00, 0x00, 0x00, 0x01,
              0x2A, 0x05, 0xF1, 0xFF,

        // uint64_t: 6000000000
        0x1B, 0x00, 0x00, 0x00, 0x01,
              0x65, 0xA0, 0xBC, 0x00
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<int64_t> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
    return 0;
}

int copy_into_container_of_int128()
{
    const std::vector<uint8_t> data = {
        0x87, // array(7)

        // 42
        0x18, 0x2A,

        // -42
        0x38, 0x29,

        // 100000
        0x1A, 0x00, 0x01, 0x86, 0xA0,

        // 9223372036854775807 (INT64_MAX)
        0x1B, 0x7F, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // -9223372036854775808 (INT64_MIN)
        0x3B, 0x7F, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // 18446744073709551615 (UINT64_MAX)
        0x1B, 0xFF, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // -18446744073709551616 (minimum CBOR integer)
        0x3B, 0xFF, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<jsoncons::int128> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
    return 0;
}

#if defined(__STDCPP_FLOAT128_T__)
    #include <stdfloat>
#endif

int copy_into_container_of_float128()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x53, // Tag 83: float128 big-endian
        0x58, 0x30, // Byte string of 48 bytes

        // 1.5
        0x3F, 0xFF, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // -2.25
        0xC0, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // 3.125
        0x40, 0x00, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::float128);

#if defined(__STDCPP_FLOAT128_T__)
    std::vector<std::float128_t> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
#endif
    return 0;
}

void print_element(const cbor::ondemand::cbor_item& item)
{
    switch (item.type())
    {
        case cbor::ondemand::cbor_type::unsigned_integer:
        case cbor::ondemand::cbor_type::negative_integer:
        {
            auto result = item.get_int64();
            if (result)
            {
                std::cout << *result << "\n";
            }
            else
            {
                auto val_result= item.get_full_integer();
                if (val_result)
                {
                    auto val = *val_result;
                    if (val.is_negative)
                    {
                        jsoncons::int128 temp = -1 - jsoncons::int128(val.argument);
                        std::cout << temp << "\n";
                    }
                    else
                    {
                        std::cout << val.argument << "\n";
                    }
                }
            }
            break;
        }
        case cbor::ondemand::cbor_type::float16:
        case cbor::ondemand::cbor_type::float32:
        case cbor::ondemand::cbor_type::float64:
        {
            auto val_result = item.get_double();
            if (val_result)
            {
                std::cout << *val_result << "\n";
            }
            else
            {
                std::cout << val_result.error().message() << "\n";
            }
            break;
        }
        case cbor::ondemand::cbor_type::boolean:
        {
            auto val_result = item.get_bool();
            if (val_result)
            {
                std::cout << std::boolalpha << *val_result << "\n";
            }
            else
            {
                std::cout << val_result.error().message() << "\n";
            }
            break;
        }
        case cbor::ondemand::cbor_type::text_string:
        {
            if (item.indefinite())
            {
                std::string buf;
                auto result = item.copy_string(buf);
                if (result)
                {
                    std::cout << buf << "\n";
                }
                else
                {
                    std::cout << result.error().message() << "\n";
                }
            }
            else
            {
                auto result = item.get_string();
                if (result)
                {
                    std::cout << *result << "\n";
                }
                else
                {
                    std::cout << result.error().message() << "\n";
                }
            }
        }
        default:
            std::cout << "Unsupported type\n";
            break;
    }
}

int heterogeneous_array_example()
{
    const std::vector<uint8_t> data = {
        0x89,                         // Array with 9 elements

        // Definite-length text string: "Hello"
        0x65, 0x48, 0x65, 0x6C, 0x6C, 0x6F,

        // Indefinite-length text string: "Hello world"
        0x7F,
        0x65, 0x48, 0x65, 0x6C, 0x6C, 0x6F,
        0x66, 0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64,
        0xFF,

        // Unsigned integer: 42
        0x18, 0x2A,

        // Negative integer: -42
        0x38, 0x29,

        // Negative integer: -9223372036854775809 (outside int64_t range)
        0x3B, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Half-precision floating-point value: 1.5
        0xF9, 0x3E, 0x00,

        // Single-precision floating-point value: -2.25
        0xFA, 0xC0, 0x10, 0x00, 0x00,

        // Double-precision floating-point value: 3.125
        0xFB, 0x40, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Boolean: true
        0xF5
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_array());

    for (auto child : item.children())
    {
        print_element(child);
    }
    return 0;
}

int tags_example()
{
    const std::vector<uint8_t> data = {
        0xD9, 0xD9, 0xF7,                   // Tag 55799: Self-described CBOR
        0xD6,                               // Tag 22: Expected base64 conversion
        0xD8, 0x18,                         // Tag 24: Encoded CBOR data item
        0x46,                               // Byte string, 6 bytes
        0x65,                               // Embedded text string, 5 bytes
        0x48, 0x65, 0x6C, 0x6C, 0x6F        // "Hello"
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::cout << "(1) ";
    std::size_t i = 0;
    for (auto tag : item.tags())
    {
        if (i++)
        {
            std::cout << ", ";
        }
        std::cout << tag;
    }

    std::cout << "\n\n(2) " << item.tags().front() << "\n";
    return 0;
}

int reverse_tags_example()
{
    const std::vector<uint8_t> data = {
        0xD9, 0xD9, 0xF7,                   // Tag 55799: Self-described CBOR
        0xD6,                               // Tag 22: Expected base64 conversion
        0xD8, 0x18,                         // Tag 24: Encoded CBOR data item
        0x46,                               // Byte string, 6 bytes
        0x65,                               // Embedded text string, 5 bytes
        0x48, 0x65, 0x6C, 0x6C, 0x6F        // "Hello"
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::cout << "(1) ";
    std::size_t i = 0;
    for (auto tag : item.reverse_tags())
    {
        if (i++)
        {
            std::cout << ", ";
        }
        std::cout << tag;
    }

    std::cout << "\n\n(2) " << item.reverse_tags().front() << "\n";
    return 0;
}

int validate_utf8_example()
{
    const std::vector<uint8_t> data = {
        0x83,                               // Array, 3 elements

        0x65,                               // Text string, 5 bytes
        0x48, 0x65, 0x6C, 0x6C, 0x6F,       // "Hello"

        0x63,                               // Text string, 3 bytes
        0x61, 0xFF, 0x62,                   // Invalid UTF-8

        0x7F,                               // Indefinite-length text string
            0x65,                           // Text string, 5 bytes
            0x48, 0x65, 0x6C, 0x6C, 0x6F,   // "Hello"
            0x63,                           // Text string, 3 bytes
            0x61, 0xFF, 0x62,               // Invalid UTF-8
        0xFF                                // Break
    };

    auto result = cbor::ondemand::read_item(data,
        cbor::ondemand::read_options{}.validate_utf8(false));

    if (!result)
    {
        std::cerr << result.error().message() << "\n";
        return 1;
    }

    for (auto child : (*result).children())
    {
        auto validation_result = cbor::ondemand::validate_utf8(child);

        if (validation_result)
        {
            std::cout << "Valid UTF-8\n";
        }
        else
        {
            std::cout << validation_result.error().message() << "\n";
        }
    }
    return 0;
}

int copy_typed_array_float16_example()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x50, // Tag 80: float16 big-endian
        0x5F,       // Indefinite-length byte string

        0x43,       // Chunk 1: 3 bytes
        0x3E, 0x00, // First value: 1.5
        0xC0,       // Second value (first byte)

        0x41,       // Chunk 2: 1 byte
        0x80,       // Second value (second byte)

        0x42,       // Chunk 3: 2 bytes
        0x42, 0x48, // Third value: pi (rounded)

        0xFF        // Break
    };


    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::float16);
    std::vector<float> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << val << "\n";
    }
    return 0;
}

int copy_typed_array_float_widening_example()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x51,             // Tag 81: float32 big-endian
        0x58, 0x24,             // Byte string, 36 bytes (9 elements)

        0xFF, 0x7F, 0xFF, 0xFF, // Lowest finite value
        0xC0, 0x10, 0x00, 0x00, // -2.25
        0x80, 0x00, 0x00, 0x00, // -0.0
        0x00, 0x00, 0x00, 0x00, //  0.0
        0x00, 0x00, 0x00, 0x01, // Smallest positive subnormal
        0x00, 0x80, 0x00, 0x00, // Smallest positive normal
        0x3F, 0xC0, 0x00, 0x00, //  1.5
        0x40, 0x49, 0x0F, 0xDB, //  pi (rounded)
        0x7F, 0x7F, 0xFF, 0xFF  // Largest finite value
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::float32);
    std::vector<double> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10) << val << "\n";
    }
    return 0;
}

int copy_typed_array_integer_widening_example()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x49, // Tag 73: int16 big-endian
        0x4A,       // Byte string, 10 bytes (5 elements)

        0x80, 0x00, // -32768
        0xFF, 0xD6, // -42
        0x00, 0x00, // 0
        0x00, 0x2A, // 42
        0x7F, 0xFF  // 32767
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::int16);

    std::vector<int32_t> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);

    for (auto val : vec)
    {
        std::cout << val << "\n";
    }
    return 0;
}

int copy_array_string()
{
    const std::vector<uint8_t> data = {
        0x84,                         // Array of 4 elements

        0x65,                         // "Hello"
        0x48, 0x65, 0x6C, 0x6C, 0x6F,

        0x60,                         // Empty string

        0x7F,                         // Indefinite-length text string
        0x65,                         // "Hello"
        0x48, 0x65, 0x6C, 0x6C, 0x6F,
        0x66,                         // " world"
        0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64,
        0xFF,                         // Break

        0x63,                         // "a\0b"
        0x61, 0x00, 0x62
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_array());

    std::vector<std::string> vec = {"old value"};
    auto r = item.copy_array(vec);
    assert(r);

    for (auto str : vec)
    {
        std::cout << str << "\n";
    }
    return 0;
}

int copy_array_byte_string()
{
    const std::vector<uint8_t> data = {
        0x84,                   // Array of 4 elements

        0x43,                   // Byte string of 3 bytes
        0x01, 0x02, 0x03,

        0x40,                   // Empty byte string

        0x5F,                   // Indefinite-length byte string
        0x42,                   // Chunk 1: 2 bytes
        0x04, 0x05,
        0x43,                   // Chunk 2: 3 bytes
        0x06, 0x07, 0x08,
        0xFF,                   // Break

        0x43,                   // Byte string of 3 bytes
        0x00, 0xFF, 0x00
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_array());

    std::vector<std::vector<uint8_t>> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto bstr : vec)
    {
        std::cout << jsoncons::byte_string_view(bstr) << "\n";
    }
    return 0;
}

int copy_array_boolean()
{
    const std::vector<uint8_t> data = {
        0x85, // Array of 5 elements
        0xF5, // true
        0xF4, // false
        0xF4, // false
        0xF5, // true
        0xF5  // true
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_array());

    std::vector<bool> vec;
    auto r = item.copy_array(vec);
    assert(r);

    std::cout << std::boolalpha;
    for (bool element : vec)
    {
        std::cout << std::boolalpha << element << "\n";
    }
    std::cout << std::noboolalpha;
    return 0;
}

int copy_typed_array_uint64_into_vector_int64()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x43, // Tag 67: uint64, big-endian
        0x5F,       // Indefinite-length byte string

        0x4B,       // Chunk 1: 11 bytes
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00,

        0x4D,       // Chunk 2: 13 bytes
        0x00, 0x00, 0x00, 0x00, 0x2A,
        0x00, 0x00, 0x00, 0x01, 0x2A, 0x05, 0xF2, 0x00,

        0x45,       // Chunk 3: 5 bytes
        0x7F, 0xFF, 0xFF, 0xFF, 0xFF,

        0x4B,       // Chunk 4: 11 bytes
        0xFF, 0xFF, 0xFE,
        0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,

        0xFF        // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_typed_array());

    std::vector<int64_t> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
    return 0;
}

int attempt_copy_typed_array_int32_with_neg_into_vector_uint64()
{
    const std::vector<uint8_t> data = {
        0xD8, 0x4A, // Tag 74: int32, big-endian
        0x54,       // Byte string of 20 bytes

        0x00, 0x00, 0x00, 0x00, // 0
        0x00, 0x00, 0x00, 0x2A, // 42
        0xFF, 0xFE, 0x79, 0x60, // -100000
        0x7F, 0xFF, 0xFF, 0xFE, // 2147483646
        0x7F, 0xFF, 0xFF, 0xFF  // 2147483647
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_typed_array());

    std::vector<uint64_t> vec;
    auto r = item.copy_typed_array(vec);
    if (!r)
    {
        std::cout << r.error().message() << "\n";
    }

    return 0;
}

int main()
{
    std::cout << "cbor::ondemand examples\n\n";

    retrieve_entry_by_unsigned_integer_key();
    std::cout << "\n";
    retrieve_bignum();
    std::cout << "\n";
    retrieve_integer();
    std::cout << "\n";
    indefinite_length_string_chunks();
    std::cout << "\n";
    array_children();
    std::cout << "\n";
    definite_length_map_children();
    std::cout << "\n";
    indefinite_length_map_children();
    std::cout << "\n";
    copy_typed_array_of_double_big_endian();
    std::cout << "\n";
    copy_typed_array_of_double_little_endian();
    std::cout << "\n";
    copy_typed_array_of_double_type_mismatch();

    std::cout << "\n";
    tag_40_row_major_storage();
    std::cout << "\n";
    tag_1040_column_major_storage();
    std::cout << "\n";
    copy_array_of_mixed_floating_point();
    std::cout << "\n";
    copy_array_of_mixed_integers();

    std::cout << "\n";
    copy_indefinite_length_string();
    std::cout << "\n";
    copy_array_of_mixed_floating_point();
    std::cout << "\n";
    get_definite_length_string();
    std::cout << "\n";
    get_definite_length_byte_string();
    std::cout << "\n";
    indefinite_length_byte_string();
    std::cout << "\n";
    retrieve_bigdecimal();
    std::cout << "\n";
    retrieve_bigdecimal_full_exp();
    std::cout << "\n";
    retrieve_bigfloat_full_exp();
    std::cout << "\n";
    copy_into_container_of_int128();
    std::cout << "\n";
    copy_into_container_of_float128();

    std::cout << "\n";
    heterogeneous_array_example();

    std::cout << "\n";
    find_by_string_key();
    std::cout << "\n";
    find_by_string_key_with_hint();

    std::cout << "\n";
    cbor_ondemand_example();

    std::cout << "\n";
    retrieve_bigfloat();

    std::cout << "\n";
    definite_length_string_invalid_utf8();
    std::cout << "\n";
    indefinite_length_string_invalid_utf8();

    std::cout << "\n";
    read_options_example();

    std::cout << "\n";
    date_time_string_tag_example();

    std::cout << "\n";
    uri_string_tag_example();

    std::cout << "\n";
    find_by_string_key();
    std::cout << "\n";
    find_by_string_key_with_hint();

    std::cout << "\n";
    retrieve_entry_by_string_key();
    std::cout << "\n";
    retrieve_entry_by_unsigned_integer_key();
    std::cout << "\n";
    first_example();
    std::cout << "\n";
    tags_example();
    std::cout << "\n";
    reverse_tags_example();

    std::cout << "\n";
    validate_utf8_example();

    std::cout << "\n";
    copy_typed_array_float16_example();
    std::cout << "\n";
    copy_typed_array_float_widening_example();

    std::cout << "\n";
    copy_typed_array_integer_widening_example();

    std::cout << "\n";
    copy_array_string();

    std::cout << "\n";
    copy_array_byte_string();

    std::cout << "\n";
    copy_array_boolean();

    std::cout << "\n";
    copy_typed_array_uint64_into_vector_int64();

    std::cout << "\n";
    attempt_copy_typed_array_int32_with_neg_into_vector_uint64();
}

