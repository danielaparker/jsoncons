### jsoncons::cbor::ondemand::cbor_type

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class cbor_type : uint8_t
{
    unsigned_integer = 0,
    negative_integer = 0x20,
    byte_string      = 0x40,
    text_string      = 0x60,
    array            = 0x80,
    map              = 0xa0,
    simple           = 0xe0,

    // Major type 7 specializations
    boolean          = 0xf5,
    null             = 0xf6,
    undefined        = 0xf7,
    float16          = 0xf9,
    float32          = 0xfa,
    float64          = 0xfb,

    // Semantic tag types: 0x100 + tag
    bignum           = 0xfc,
    bigdecimal       = 0xfd,
    bigfloat         = 0xfe,
    typed_array      = 0xa4,
    multi_dim_array  = 0x8C, 
};                   
```

The enum `cbor_type` groups and splits CBOR major types using additional information and the innermost tag 
to present a logical type mapping. You can still access a [cbor_item](cbor_item.md)'s raw CBOR type 
information using the `major_type()`, `additional_info()`, `tags()` and `reverse_tags()` functions.  

### Mapping rules
       
| CBOR Major Type | cbor_type | Mapping rule |
| --- | --- | --- |
| 0: Unsigned Integer | `unsigned_integer` | Exact match |
| 1: Negative Integer | `negative_integer` | Exact match |
| 2: Byte String | `byte_string`<br>`bignum`<br>`typed_array` | Major Type 2 is split into distinct `cbor_type` constants based on the innermost tag |
| 3: Text String | `text_string` | Exact match |
| 4: Array | `array`<br>`bigdecimal`<br>`bigfloat`<br>`multi_dim_array` | Major Type 4 is split into distinct `cbor_type` constants based on the innermost tag |
| 5: Map | `map` | Exact match |
| 6: Tag | n/a | Excluded |
| 7: Simple | `simple`<br>`boolean`<br>`null`<br>`undefined`<br>`float16`<br>`float32`<br>`float64` | Major Type 7 is split into distinct `cbor_type` constants based on the 5-bit Additional Information field. |
