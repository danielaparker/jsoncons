### jsoncons::cbor::ondemand::cbor_type

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class cbor_type : uint8_t
{
    integer          = 0,
    byte_string      = 0x40,
    text_string      = 0x60,
    array            = 0x80,
    map              = 0xa0,
    boolean          = 0xf5,
    null             = 0xf6,
    undefined        = 0xf7,
    float16          = 0xf9,
    float32          = 0xfa,
    float64          = 0xfb,
    bignum           = 0xfc,
    bigdecimal       = 0xfd,
    bigfloat         = 0xfe,
    simple           = 0xe0,
};                   
``

### Mapping rules

CBOR Major Type                           |cbor_type                        | Mapping rule 
------------------------------------------|---------------------------------|---------------
0: Unsigned Integer<br>1: Negative Integer|integer                          |Both Major Types 0 and 1 map to **integer**
2: Byte String                            |byte_string<br>bignum           |Major Type 2 is split into distinct cbor_type constants based on the innermost tag
3: Text String                            |test_string                      |Direct match
4: Array                                  |array<br>bigdecimal<br>bigfloat|Major Type 2 is split into distinct cbor_type constants based on the innermost tag
5: Map                                    |map                              |Direct match
6: Tag                                    |&nbsp;                           |Excluded 
7: Simple                                 |simple<br>boolean<br>null<br>undefined<br>float16<br>float32<br>float64|Major Type 7 is split into distinct cbor_type constants based on the 5-bit Additional Information field.

