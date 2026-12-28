### jsoncons::cbor::ondemand::cbor_item::copy_typed_array

```cpp
template <typename ResizableArray>
access_result<void> copy_typed_array(ResizableArray& dest) const;
```
Copies the elements of a CBOR typed array into the destination container, 
resizing it as necessary.  The byte order of the encoded elements is 
adjusted as necessary, and numerical conversions are performed where 
applicable.  

Both definite-length and indefinite-length byte strings are supported.  
For an indefinite-length byte string, individual elements may span chunk 
boundaries.  

No additional dynamically allocated working storage is required.  The 
destination container is used as working storage when necessary.  

The underlying bytes of a typed array can also be accessed as a CBOR byte 
string, but interpretation of the encoded elements is left to the caller.  

#### Return value

An `access_result<void>` indicating success or containing an unexpected value 
of type [access_error](access_error.md).

A `type_mismatch` error is returned if any of the following conditions holds:

- The item is not a CBOR typed array.
- The typed array tag is incompatible with the destination element type.
- The total length of the underlying byte string is not a multiple of the encoded element size.

A `result_out_of_range error` is returned if an integer value is not 
representable in the destination element type, or if the required number 
of elements is not representable in the destination container's size_type.  

If an unexpected value is returned, `dest` is unchanged.

#### Type requirements

<table border="0">
  <tr>
    <td style="vertical-align: top;"><code>ResizableArray</code></td>
    <td>A type that provides mutable, contiguous storage for a variable
    number of elements. It must have member types <code>value_type</code>
    and <code>size_type</code> and provide the following member functions
    with the usual semantics:
    <ul>
      <li><code>data()</code>, returning <code>value_type*</code></li>
      <li><code>size()</code>, returning <code>size_type</code></li>
      <li><code>resize(size_type)</code></li>
      <li><code>operator[](size_type)</code>, returning <code>value_type&</code></li>
    </ul>
    The standard container <code>std::vector</code> (except
    <code>std::vector&lt;bool&gt;</code>) satisfies these requirements.
    </td>
  </tr>
</table>

The member type ResizableArray::value_type must be one of the following:

- `uint8_t`, `uint16_t`, `uint32_t`, or `uint64_t`.
- `int8_t`, `int16_t`, `int32_t`, or `int64_t`.
- A 4-byte `float` with an IEEE 754 binary32 representation.
- An 8-byte `double` with an IEEE 754 binary64 representation.
- A trivially copyable 16-byte type with an object representation suitable for storing IEEE 754 binary128 values.

#### Conversions 

The following combinations of destination element types and encoded element types are supported:

Destination element type	    | Encoded element types
--------------------------------|-----------------------
Signed or unsigned integer type	| Signed and unsigned integers of equal or smaller width
`float`	                        | Half-precision and single-precision floating-point
`double`	                    | Half-precision, single-precision, and double-precision floating-point
T such that sizeof(T) == 16	    | Quadruple-precision floating-point
 
Both big-endian and little-endian encodings are supported.  Unsigned 8-bit 
integers include those encoded with the `ta-uint8-clamped` tag.  

Integer values may be converted to a signed or unsigned integer type of 
equal or greater width.  If any value is not representable in the 
destination element type, a result_out_of_range error is returned.  

No other numerical conversions are performed.

For quadruple-precision floating-point typed arrays, it is the caller's 
responsibility to ensure that the destination element type has a suitable 
object representation.  

#### Exceptions

Any exceptions thrown by `resize()`.  If `resize()` throws, `dest` is unchanged 
provided that `resize()` offers the strong exception guarantee.  

#### Complexity

Linear in the encoded size of the typed array, plus the complexity of 
resizing the destination container.  

Constant auxiliary space, excluding storage provided by the destination container.

### Examples

#### Copy a big-endian double-precision floating-point typed array

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::float64);
    std::vector<double> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << std::setprecision(16) << val << "\n";
    }
    return 0;
}
```
Output:
```
1.5
-2.25
3.141592653589793
```

#### Copy a little-endian double-precision floating-point typed array

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
    assert(item.is_typed_array());
    assert(item.element_type() == cbor::typed_array_type::float64);
    std::vector<double> vec;
    auto r = item.copy_typed_array(vec);
    assert(r);
    for (auto val : vec)
    {
        std::cout << std::setprecision(16) << val << "\n";
    }
    return 0;
}
```
Output:
```
1.5
-2.25
3.141592653589793
```

#### Copy a big-endian half-precision floating-point typed array into a container of float

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
        std::cout << std::setprecision(8) << val << "\n";
    }
}
```
Output:
```
1.5
-2.25
3.140625
```

#### Copy a big-endian single-precision floating-point typed array into a container of double

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <iomanip>
#include <limits>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
}
```
Output:
```
-3.40282347e+38
-2.25
-0
0
1.40129846e-45
1.17549435e-38
1.5
3.14159274
3.40282347e+38
```

#### Copy a big-endian signed 16-bit integer typed array into a container of int32_t

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
}
```
Output:
```
-32768
-42
0
42
32767
```

#### Attempt to copy a double-precision floating-point typed array into a container of float

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
    assert(item.is_typed_array());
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
```
Output:
```
The CBOR value's type is incompatible with the requested type
```

#### Copy a big-endian quadruple-precision floating-point typed array

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

#include <vector>
#if defined(__STDCPP_FLOAT128_T__)
    #include <stdfloat>
#endif
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
#else
    std::cout << "std::float128_t is not supported\n";
#endif
}
```
Output:
```
1.5f128
-2.25f128
3.125f128
```

#### Copy an unsigned 64-bit integer typed array into a container of int64_t

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
}
```
Output:
```
0
42
5000000000
9223372036854775806
9223372036854775807
```

#### Attempt to copy a signed 32-bit integer typed array containing a negative value into a container of uint64_t

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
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
```
Output:
```
A numeric item is out of range
```

