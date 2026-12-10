### jsoncons::cbor::typed_array_element_type

```cpp
#include <jsoncons_ext/cbor/cbor_common.hpp>

enum class typed_array_element_type : uint8_t
{
    uint8,          // 0x40
    uint8_clamped,  // 0x44
    uint16,         // 0x41, 0x45
    uint32,         // 0x42, 0x46
    uint64,         // 0x43, 0x47
    int8,           // 0x48
    int16,          // 0x49, 0x4d
    int32,          // 0x4a, 0x4e
    int64,          // 0x4b, 0x4f
    float16,        // 0x50, 0x54
    float32,        // 0x51, 0x55
    float64,        // 0x52, 0x56
    float128        // 0x53, 0x57
};
```
