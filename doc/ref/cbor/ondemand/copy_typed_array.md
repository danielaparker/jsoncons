### jsoncons::cbor::ondemand::cbor_item::copy_typed_array

```cpp
template <typename ResizableArray>
access_result<void> copy_typed_array(ResizableArray& dest) const;
```
Resizes the destination container to the number of elements in the CBOR 
typed array.  For a definite-length byte string, copies its contents into 
the destination storage using std::memcpy.  For an indefinite-length byte 
string, copies the contents of each chunk consecutively into the 
destination storage using std::memcpy. The byte order of each element 
is then adjusted in place as necessary.  

The underlying bytes of a typed array can also be accessed as a CBOR byte string, 
but interpretation of the encoded elements is left to the caller.

#### Return value

An access_result<void> indicating success or containing an unexpected value of type access_error.

If an unexpected value is returned, dest is unchanged.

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
- A trivially copyable type `T` such that `sizeof(T) == 16`, with an object representation suitable for storing IEEE 754 binary128 representations.

The following combinations of destination element types and CBOR typed array tags are supported:

Destination element type        | CBOR typed array tag
--------------------------------|---------------------
`uint8_t`                       |`ta-uint8`,`ta-uint8-clamped`
`uint16_t`                      |`ta-uint16be`,`ta-uint16le`,`ta-float16be`,`ta-float16le`
`uint32_t`                      |`ta-uint32be`,`ta-uint32le`
`uint64_t`                      |`ta-uint64be`,`ta-uint64le`
`int8_t`                        |`ta-sint8`
`int16_t`                       |`ta-sint16be`,`ta-sint16le`
`int32_t`                       |`ta-sint32be`,`ta-sint32le` 
`int64_t`                       |`ta-sint64be`,`ta-sint64le`
4 byte `float`                  |`ta-float32be`,`ta-float32le`  
8 byte `double`                 |`ta-float64be`,`ta-float64le`
`T` such that `sizeof(T) = 16`  |`ta-float128be`,`ta-float128le` 

If the item is not a CBOR typed array or its typed array 
tag is incompatible with the destination element type, 
a type_mismatch error is returned. 

#### Conversions 
 
No numerical conversions are performed. The byte order of each encoded element is adjusted to match the native byte order.

For quadruple-precision floating-point typed arrays, it is the caller's responsibility to ensure that the destination element type has a suitable object representation.

#### Exceptions

Any exceptions thrown by `resize()`. If `resize()` throws, `dest` is unchanged.

### Examples

#### Copy a big-endian double-precision floating-point typed array

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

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

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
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
#include <iostream>
#include <cassert>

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

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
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

#### Attempt to copy a double-precision floating-point typed array into a container of float

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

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

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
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

#if defined(__STDCPP_FLOAT128_T__)
    #include <stdfloat>
#endif
#include <iostream>
#include <cassert>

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

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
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
    assert(vec.size() == 3);
    assert(vec[0] == 1.5f128);
    assert(vec[1] == -2.25f128);
    assert(vec[2] == 3.125f128);
#endif
}
```

