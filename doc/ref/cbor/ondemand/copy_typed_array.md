### jsoncons::cbor::ondemand::cbor_item::copy_typed_array

```cpp
template <typename ResizableArray>
access_result<void> copy_typed_array(ResizableArray& dest) const;
```

#### Return value

An access_result<void> indicating success or containing an unexpected value of type access_error.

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

The underlying bytes of a typed array can also be accessed as a CBOR byte string, 
but interpretation of the encoded elements is left to the caller.

#### Exceptions

Any exceptions thrown by `resize()`. If `resize()` throws, `dest` is unchanged.

### Examples

#### Copy a tag 0x52 typed array (big-endian IEEE 754 64-bit floating-point), encoded as an indefinite-length byte string with three chunks,
into a caller-provided container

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

#### Same example except with tag 0x56 (little-endian IEEE 754 64-bit floating-point)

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

#### Same example except with a type mismatch (cannot copy 64-bit floating-point type array into std::vector<float>)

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
