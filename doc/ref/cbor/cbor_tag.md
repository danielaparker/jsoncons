### jsoncons::cbor::cbor_tag

```cpp
#include <jsoncons_ext/cbor/cbor_common.hpp>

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
};
```

