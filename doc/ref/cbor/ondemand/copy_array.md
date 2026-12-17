### jsoncons::cbor::ondemand::cbor_item::copy_array

```cpp
template <typename BackInsertable>
access_result<void> copy_array(BackInsertable& dest) const;
```
Copies the elements of a CBOR array into the destination container, first clearing it and 
then appending each element converted to `BackInsertable::value_type`.

#### Return value

An access_result<void> indicating success or containing an unexpected value of type [access_error](access_error.md).

If an unexpected value is returned, `dest` may have been modified.

#### Type requirements

<table border="0">
  <tr>
    <td style="vertical-align: top;"><code>BackInsertable</code></td>
    <td>A container type that supports clearing and appending elements. 
    It must have member type <code>value_type</code> and provide the following member functions with the usual semantics:
    <ul>
      <li><code>clear() noexcept</code></li>
      <li><code>push_back(value_type)</code></li>
    </ul>
    The standard containers <code>std::vector</code>, <code>std::deque</code>, and <code>std::list</code> satisfy these requirements
    when instantiated with a supported element type.
    </td>
  </tr>
</table>

The member type BackInsertable::value_type must be one of the following:

- A signed integer type of width 8, 16, 32, 64, or 128 bits.
- An unsigned integer type of width 8, 16, 32, 64, or 128 bits, other than `bool`.
- float or double.

Support for 128-bit integer types is implementation-dependent.

#### Conversions

The following conversions are supported:

Destination element type | Accepted CBOR types
-------------------------|----------------------
Unsigned integer type	 | Unsigned integer
Signed integer type	     | Unsigned integer, negative integer
float	                 | Half-precision and single-precision floating-point
double	                 | Half-precision, single-precision, and double-precision floating-point

A CBOR type not accepted for the destination element type results in a `type_mismatch` error.

If an accepted CBOR integer value is not representable in the destination element type, a 
`result_out_of_range` error is returned.

#### Exceptions

Any exceptions thrown by `push_back()`. If an exception is thrown, dest may have been modified.

### Examples

#### Copy an array of floating-point values into a container of doubles

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0x86,                                                 // array(6)
        0xf9, 0x3e, 0x00,                                     // float16(1.5)
        0xfa, 0x40, 0x20, 0x00, 0x00,                         // float32(2.5)
        0xfb, 0x40, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // float64(3.5)
        0xf9, 0x44, 0x00,                                     // float16(4.0)
        0xfa, 0x40, 0xb0, 0x00, 0x00,                         // float32(5.5)
        0xfb, 0x40, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // float64(6.25)
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
    auto item = *item_result;
    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<double> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
    return 0;
}
```
Output:
```
1.5
2.5
3.5
4
5.5
6.25
```

#### Copy an array of integer values into a container of 64-bit integers

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0x87, // Array of 7 elements

        // 1000
        0x19, 0x03, 0xE8,

        // -1000
        0x39, 0x03, 0xE7,

        // 100000
        0x1A, 0x00, 0x01, 0x86, 0xA0,

        // -100000
        0x3A, 0x00, 0x01, 0x86, 0x9F,

        // 5000000000
        0x1B, 0x00, 0x00, 0x00, 0x01,
              0x2A, 0x05, 0xF2, 0x00,

        // -5000000000
        0x3B, 0x00, 0x00, 0x00, 0x01,
              0x2A, 0x05, 0xF1, 0xFF,

        // 6000000000
        0x1B, 0x00, 0x00, 0x00, 0x01,
              0x65, 0xA0, 0xBC, 0x00
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
    auto item = *item_result;
    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<int64_t> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
    return 0;
}
```
Output:
```
1000
-1000
100000
-100000
5000000000
-5000000000
6000000000
```

#### Copy an array of integer values into a container of 128-bit integers

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0x87, // array(7)

        // 42
        0x18, 0x2A,

        // -42
        0x38, 0x29,

        // 100000
        0x1A, 0x00, 0x01, 0x86, 0xA0,

        // 9223372036854775807 (INT64_MAX)
        0x1B, 0x7F, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // -9223372036854775808 (INT64_MIN)
        0x3B, 0x7F, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // 18446744073709551615 (UINT64_MAX)
        0x1B, 0xFF, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF,

        // -18446744073709551616 (minimum CBOR integer)
        0x3B, 0xFF, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0xFF
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    assert(item.type() == cbor::ondemand::cbor_type::array);
    std::vector<jsoncons::int128> vec;
    auto r = item.copy_array(vec);
    assert(r);

    for (auto element : vec)
    {
        std::cout << element << "\n";
    }
}
```
Output:
```
42
-42
100000
9223372036854775807
-9223372036854775808
18446744073709551615
-18446744073709551616
```

