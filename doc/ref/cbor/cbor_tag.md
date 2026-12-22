### jsoncons::cbor::cbor_tag

```cpp
#include <jsoncons_ext/cbor/cbor_common.hpp>

enum class cbor_tag : uint64_t {
    // RFC 8949: Concise Binary Object Representation (CBOR)
    date_time_string         = 0,
    epoch_time               = 1,
    positive_bignum          = 2,
    negative_bignum          = 3,
    decimal_fraction         = 4,
    bigfloat                 = 5,
    expected_base64url       = 21,
    expected_base64          = 22,
    expected_base16          = 23,
    encoded_cbor             = 24,
    uri                      = 32,
    base64url                = 33,
    base64                   = 34,
    regex                    = 35,
    mime_message             = 36,
    self_described_cbor      = 55799,

    // RFC 9052: CBOR Object Signing and Encryption (COSE)
    cose_encrypt0            = 16,
    cose_mac0                = 17,
    cose_sign1               = 18,
    cose_encrypt             = 96,
    cose_mac                 = 97,
    cose_sign                = 98,

    // RFC 8746: CBOR Tags for Typed Arrays

    // Unsigned integers
    ta_uint8                 = 64,
    ta_uint8_clamped         = 68,
    ta_uint16_be             = 65,
    ta_uint16_le             = 69,
    ta_uint32_be             = 66,
    ta_uint32_le             = 70,
    ta_uint64_be             = 67,
    ta_uint64_le             = 71,

    // Signed integers
    ta_int8                  = 72,
    ta_int16_be              = 73,
    ta_int16_le              = 77,
    ta_int32_be              = 74,
    ta_int32_le              = 78,
    ta_int64_be              = 75,
    ta_int64_le              = 79,

    // Floating-point numbers
    ta_float16_be            = 80,
    ta_float16_le            = 84,
    ta_float32_be            = 81,
    ta_float32_le            = 85,
    ta_float64_be            = 82,
    ta_float64_le            = 86,
    ta_float128_be           = 83,
    ta_float128_le           = 87,

    // Additional array tags
    multi_array_row_major    = 40,
    homogeneous_array        = 41,
    multi_array_column_major = 1040
};
```

