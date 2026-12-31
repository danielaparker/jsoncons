// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_CBOR_CBOR_COMMON_HPP
#define JSONCONS_EXT_CBOR_CBOR_COMMON_HPP

#include <cstddef>
#include <cstdint>

#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/json_visitor.hpp>

// 0x00..0x17 (0..23)
#define JSONCONS_EXT_CBOR_0x00_0x17 \
    0x00:case 0x01:case 0x02:case 0x03:case 0x04:case 0x05:case 0x06:case 0x07:case 0x08:case 0x09:case 0x0a:case 0x0b:case 0x0c:case 0x0d:case 0x0e:case 0x0f:case 0x10:case 0x11:case 0x12:case 0x13:case 0x14:case 0x15:case 0x16:case 0x17

#define JSONCONS_EXT_CBOR_ARRAY_TAGS \
    0x40:case 0x41:case 0x42:case 0x43:case 0x44:case 0x45:case 0x46:case 0x47:case 0x48:case 0x49:case 0x4a:case 0x4b:case 0x4c:case 0x4d:case 0x4e:case 0x4f:case 0x50:case 0x51:case 0x52:case 0x53:case 0x54:case 0x55:case 0x56:case 0x57    

namespace jsoncons { 
namespace cbor { 

JSONCONS_INLINE_CONSTEXPR std::uint64_t no_tag = std::uint64_t(-1);

enum class cbor_major_type : uint8_t
{
    unsigned_integer = 0x00,
    negative_integer = 0x01,
    byte_string = 0x02,
    text_string = 0x03,
    array = 0x04,
    map = 0x05,   
    tag = 0x06,
    simple = 0x7
};

constexpr bool allows_indefinite_length(cbor_major_type type) noexcept
{
    return type >= cbor_major_type::byte_string &&
           type <= cbor_major_type::map;
}

constexpr bool is_string(cbor_major_type type) noexcept
{
    return type == cbor_major_type::byte_string ||
           type == cbor_major_type::text_string;
}

constexpr bool is_container(cbor_major_type type) noexcept
{
    return (static_cast<uint8_t>(type) & 0xfe) ==
           static_cast<uint8_t>(cbor_major_type::array);
}

constexpr bool is_integer(cbor_major_type type) noexcept
{
    return type <= cbor_major_type::negative_integer;
}

enum class typed_array_type : uint8_t
{
    uint8         = 0x40,
    uint8_clamped = 0x44,
    uint16        = 0x41, // 0x41, 0x45
    uint32        = 0x42, // 0x42, 0x46
    uint64        = 0x43, // 0x43, 0x47
    int8          = 0x48,
    int16         = 0x49, // 0x49, 0x4d
    int32         = 0x4a, // 0x4a, 0x4e
    int64         = 0x4b, // 0x4b, 0x4f
    float16       = 0x50, // 0x50, 0x54
    float32       = 0x51, // 0x51, 0x55
    float64       = 0x52, // 0x52, 0x56
    float128      = 0x53  // 0x53, 0x57
};

constexpr bool is_unsigned_integer(typed_array_type type) noexcept
{
    return (uint8_t)type >= 0x40 && (uint8_t)type <= 0x44;
}

constexpr bool is_signed_integer(typed_array_type type) noexcept
{
    return (uint8_t)type >= 0x48 && (uint8_t)type <= 0x4b;
}

constexpr typed_array_type typed_array_element_type(uint64_t tag) noexcept
{
    return (tag >= 0x40 && tag <= 0x57 && tag != 0x4C)
        ? static_cast<typed_array_type>(tag & ~uint64_t{0x04})
        : typed_array_type{};
}

constexpr std::size_t typed_array_element_size(uint64_t tag) noexcept
{
    return std::size_t{1} << ((tag & 0x03) + ((tag & 0x10) != 0));
}

constexpr jsoncons::endian typed_array_endian(uint64_t tag) noexcept
{
    return (tag & 0x04) != 0 ? jsoncons::endian::little : jsoncons::endian::big; 
}

namespace cbor_tag {
    // RFC 8949: Concise Binary Object Representation (CBOR)
    JSONCONS_INLINE_CONSTEXPR uint64_t date_time_string         = 0;
    JSONCONS_INLINE_CONSTEXPR uint64_t epoch_time               = 1;
    JSONCONS_INLINE_CONSTEXPR uint64_t positive_bignum          = 2;
    JSONCONS_INLINE_CONSTEXPR uint64_t negative_bignum          = 3;
    JSONCONS_INLINE_CONSTEXPR uint64_t decimal_fraction         = 4;
    JSONCONS_INLINE_CONSTEXPR uint64_t bigfloat                 = 5;
    JSONCONS_INLINE_CONSTEXPR uint64_t expected_base64url       = 21;
    JSONCONS_INLINE_CONSTEXPR uint64_t expected_base64          = 22;
    JSONCONS_INLINE_CONSTEXPR uint64_t expected_base16          = 23;
    JSONCONS_INLINE_CONSTEXPR uint64_t encoded_cbor             = 24;
    JSONCONS_INLINE_CONSTEXPR uint64_t uri                      = 32;
    JSONCONS_INLINE_CONSTEXPR uint64_t base64url                = 33;
    JSONCONS_INLINE_CONSTEXPR uint64_t base64                   = 34;
    JSONCONS_INLINE_CONSTEXPR uint64_t regex                    = 35;
    JSONCONS_INLINE_CONSTEXPR uint64_t mime_message             = 36;
    JSONCONS_INLINE_CONSTEXPR uint64_t self_described_cbor      = 55799;

    // RFC 9052: CBOR Object Signing and Encryption (COSE)
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_encrypt0            = 16;
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_mac0                = 17;
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_sign1               = 18;
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_encrypt             = 96;
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_mac                 = 97;
    JSONCONS_INLINE_CONSTEXPR uint64_t cose_sign                = 98;

    // RFC 8746: CBOR Tags for Typed Arrays

    // Unsigned integers
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint8                 = 64;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint8_clamped         = 68;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint16_be             = 65;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint16_le             = 69;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint32_be             = 66;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint32_le             = 70;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint64_be             = 67;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_uint64_le             = 71;

    // Signed integers
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int8                  = 72;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int16_be              = 73;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int16_le              = 77;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int32_be              = 74;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int32_le              = 78;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int64_be              = 75;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_int64_le              = 79;

    // Floating-point numbers
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float16_be            = 80;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float16_le            = 84;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float32_be            = 81;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float32_le            = 85;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float64_be            = 82;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float64_le            = 86;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float128_be           = 83;
    JSONCONS_INLINE_CONSTEXPR uint64_t ta_float128_le           = 87;

    // Additional array tags
    JSONCONS_INLINE_CONSTEXPR uint64_t multi_array_row_major    = 40;
    JSONCONS_INLINE_CONSTEXPR uint64_t homogeneous_array        = 41;
    JSONCONS_INLINE_CONSTEXPR uint64_t multi_array_column_major = 1040;
} // namespace cbor_tag

enum class array_layout
{
    row_major,
    column_major
};

constexpr cbor_major_type decode_major_type(uint8_t initial_byte) noexcept
{
    return static_cast<cbor_major_type>(initial_byte >> 5);
}

constexpr uint8_t decode_additional_info(uint8_t initial_byte) noexcept
{
    return initial_byte & 0x1f;
}

constexpr std::size_t head_size(uint8_t additional_info) noexcept
{
    return additional_info <= 23 ? 1 :
           additional_info == 24 ? 2 :
           additional_info == 25 ? 3 :
           additional_info == 26 ? 5 :
           additional_info == 27 ? 9 :
           additional_info == 31 ? 1 : 0;
}

namespace detail {

JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_010_mask = 0xE0;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_f_mask = 0x10;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_s_mask = 0x08;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_e_mask = 0x04;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_ll_mask = 0x03;

JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_010_shift = 5;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_f_shift = 4;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_s_shift = 3;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_e_shift = 2;
JSONCONS_INLINE_CONSTEXPR uint8_t cbor_array_tags_ll_shift = 0;

namespace additional_info
{
    JSONCONS_INLINE_CONSTEXPR uint8_t indefinite_length = 0x1f;
}

inline
size_t min_length_for_stringref(uint64_t index)
{
    std::size_t n;
    if (index <= 23)
    {
        n = 3;
    }
    else if (index <= 255)
    {
        n = 4;
    }
    else if (index <= 65535)
    {
        n = 5;
    }
    else if (index <= 4294967295)
    {
        n = 7;
    }
    else 
    {
        n = 11;
    }
    return n;
}

} // namespace detail 
} // namespace cbor
} // namespace jsoncons

namespace jsoncons {

// Moved from jsoncons/typed_array.hpp
// Legacy - needs to be replaced by or aliased to typed_array_type
enum class typed_array_tags
{
    uint8 = 1,
    uint16 = 2,
    uint32 = 4,
    uint64 = 8,
    int8 = 16,
    int16 = 32,
    int32 = 64,
    int64 = 128, 
    half_float = 256, 
    float32 = 512, 
    float64 = 1024
};


JSONCONS_ATTRIBUTE_NODISCARD
constexpr typed_array_tags
operator|(typed_array_tags lhs, typed_array_tags rhs) noexcept
{ return (typed_array_tags)((uint64_t)lhs | (uint64_t)rhs); }

JSONCONS_ATTRIBUTE_NODISCARD
constexpr typed_array_tags
operator&(typed_array_tags lhs, typed_array_tags rhs) noexcept
{ return (typed_array_tags)((uint64_t)lhs & (uint64_t)rhs); }

JSONCONS_ATTRIBUTE_NODISCARD
constexpr typed_array_tags
operator^(typed_array_tags lhs, typed_array_tags rhs) noexcept
{ return (typed_array_tags)((uint64_t)lhs ^ (uint64_t)rhs); }

JSONCONS_ATTRIBUTE_NODISCARD
constexpr typed_array_tags
operator~(typed_array_tags types) noexcept
{ return (typed_array_tags)~(uint64_t)types; }

constexpr typed_array_tags&
operator|=(typed_array_tags& lhs, typed_array_tags rhs) noexcept
{ return lhs = lhs | rhs; }

constexpr typed_array_tags&
operator&=(typed_array_tags& lhs, typed_array_tags rhs) noexcept
{ return lhs = lhs & rhs; }

constexpr typed_array_tags&
operator^=(typed_array_tags& lhs, typed_array_tags rhs) noexcept
{ return lhs = lhs ^ rhs; }

template <typename T>
jsoncons::span<T> typed_array_cast(jsoncons::span<uint8_t> bytes);

template <> inline
jsoncons::span<uint8_t> typed_array_cast<uint8_t>(jsoncons::span<uint8_t> bytes)
{
    return bytes;
}

template <> inline
jsoncons::span<uint16_t> typed_array_cast<uint16_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<uint16_t>{reinterpret_cast<uint16_t*>(bytes.data()), bytes.size()/sizeof(uint16_t)};
}

template <> inline
jsoncons::span<uint32_t> typed_array_cast<uint32_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<uint32_t>{reinterpret_cast<uint32_t*>(bytes.data()), bytes.size()/sizeof(uint32_t)};
}

template <> inline
jsoncons::span<uint64_t> typed_array_cast<uint64_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<uint64_t>{reinterpret_cast<uint64_t*>(bytes.data()), bytes.size()/sizeof(uint64_t)};
}

template <> inline
jsoncons::span<int8_t> typed_array_cast<int8_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<int8_t>{reinterpret_cast<int8_t*>(bytes.data()), bytes.size()};
}

template <> inline
jsoncons::span<int16_t> typed_array_cast<int16_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<int16_t>{reinterpret_cast<int16_t*>(bytes.data()), bytes.size()/sizeof(int16_t)};
}

template <> inline
jsoncons::span<int32_t> typed_array_cast<int32_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<int32_t>{reinterpret_cast<int32_t*>(bytes.data()), bytes.size()/sizeof(int32_t)};
}

template <> inline
jsoncons::span<int64_t> typed_array_cast<int64_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<int64_t>{reinterpret_cast<int64_t*>(bytes.data()), bytes.size()/sizeof(int64_t)};
}

template <> inline
jsoncons::span<float> typed_array_cast<float>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<float>{reinterpret_cast<float*>(bytes.data()), bytes.size()/sizeof(float)};
}

template <> inline
jsoncons::span<double> typed_array_cast<double>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<double>{reinterpret_cast<double*>(bytes.data()), bytes.size()/sizeof(double)};
}

template <> inline
jsoncons::span<const uint8_t> typed_array_cast<const uint8_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const uint8_t>{reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size()};
}

template <> inline
jsoncons::span<const uint16_t> typed_array_cast<const uint16_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const uint16_t>{reinterpret_cast<const uint16_t*>(bytes.data()), bytes.size()/sizeof(uint16_t)};
}

template <> inline
jsoncons::span<const uint32_t> typed_array_cast<const uint32_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const uint32_t>{reinterpret_cast<const uint32_t*>(bytes.data()), bytes.size()/sizeof(uint32_t)};
}

template <> inline
jsoncons::span<const uint64_t> typed_array_cast<const uint64_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const uint64_t>{reinterpret_cast<const uint64_t*>(bytes.data()), bytes.size()/sizeof(uint64_t)};
}

template <> inline
jsoncons::span<const int8_t> typed_array_cast<const int8_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const int8_t>{reinterpret_cast<const int8_t*>(bytes.data()), bytes.size()};
}

template <> inline
jsoncons::span<const int16_t> typed_array_cast<const int16_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const int16_t>{reinterpret_cast<const int16_t*>(bytes.data()), bytes.size()/sizeof(int16_t)};
}

template <> inline
jsoncons::span<const int32_t> typed_array_cast<const int32_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const int32_t>{reinterpret_cast<const int32_t*>(bytes.data()), bytes.size()/sizeof(int32_t)};
}

template <> inline
jsoncons::span<const int64_t> typed_array_cast<const int64_t>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const int64_t>{reinterpret_cast<const int64_t*>(bytes.data()), bytes.size()/sizeof(int64_t)};
}

template <> inline
jsoncons::span<const float> typed_array_cast<const float>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const float>{reinterpret_cast<const float*>(bytes.data()), bytes.size()/sizeof(float)};
}

template <> inline
jsoncons::span<const double> typed_array_cast<const double>(jsoncons::span<uint8_t> bytes)
{
    return jsoncons::span<const double>{reinterpret_cast<const double*>(bytes.data()), bytes.size()/sizeof(double)};
}
} // namespace jsoncons

#endif
