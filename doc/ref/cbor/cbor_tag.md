### jsoncons::cbor::cbor_tag

```cpp
#include <jsoncons_ext/cbor/cbor_common.hpp>

namespace cbor_tag {
    // RFC 8949: Concise Binary Object Representation (CBOR)
    constexpr uint64_t date_time_string         = 0;
    constexpr uint64_t epoch_time               = 1;
    constexpr uint64_t positive_bignum          = 2;
    constexpr uint64_t negative_bignum          = 3;
    constexpr uint64_t decimal_fraction         = 4;
    constexpr uint64_t bigfloat                 = 5;
    constexpr uint64_t expected_base64url       = 21;
    constexpr uint64_t expected_base64          = 22;
    constexpr uint64_t expected_base16          = 23;
    constexpr uint64_t encoded_cbor             = 24;
    constexpr uint64_t uri                      = 32;
    constexpr uint64_t base64url                = 33;
    constexpr uint64_t base64                   = 34;
    constexpr uint64_t regex                    = 35;
    constexpr uint64_t mime_message             = 36;
    constexpr uint64_t self_described_cbor      = 55799;

    // RFC 9052: CBOR Object Signing and Encryption (COSE)
    constexpr uint64_t cose_encrypt0            = 16;
    constexpr uint64_t cose_mac0                = 17;
    constexpr uint64_t cose_sign1               = 18;
    constexpr uint64_t cose_encrypt             = 96;
    constexpr uint64_t cose_mac                 = 97;
    constexpr uint64_t cose_sign                = 98;

    // RFC 8746: CBOR Tags for Typed Arrays

    // Unsigned integers
    constexpr uint64_t ta_uint8                 = 64;
    constexpr uint64_t ta_uint8_clamped         = 68;
    constexpr uint64_t ta_uint16_be             = 65;
    constexpr uint64_t ta_uint16_le             = 69;
    constexpr uint64_t ta_uint32_be             = 66;
    constexpr uint64_t ta_uint32_le             = 70;
    constexpr uint64_t ta_uint64_be             = 67;
    constexpr uint64_t ta_uint64_le             = 71;

    // Signed integers
    constexpr uint64_t ta_int8                  = 72;
    constexpr uint64_t ta_int16_be              = 73;
    constexpr uint64_t ta_int16_le              = 77;
    constexpr uint64_t ta_int32_be              = 74;
    constexpr uint64_t ta_int32_le              = 78;
    constexpr uint64_t ta_int64_be              = 75;
    constexpr uint64_t ta_int64_le              = 79;

    // Floating-point numbers
    constexpr uint64_t ta_float16_be            = 80;
    constexpr uint64_t ta_float16_le            = 84;
    constexpr uint64_t ta_float32_be            = 81;
    constexpr uint64_t ta_float32_le            = 85;
    constexpr uint64_t ta_float64_be            = 82;
    constexpr uint64_t ta_float64_le            = 86;
    constexpr uint64_t ta_float128_be           = 83;
    constexpr uint64_t ta_float128_le           = 87;

    // Multidimensional array tags (RFC 8746)
    constexpr uint64_t multi_dim_row_major      = 40;
    constexpr uint64_t multi_dim_column_major   = 1040;

    // homogeneous array tag
    constexpr uint64_t homogeneous_array        = 41;
}
```

The namespace `jsoncons::cbor::cbor_tag` defines named constants for known CBOR tag numbers.

All constants are declared `inline constexpr` when compiling with C++17 or later, and constexpr otherwise.

