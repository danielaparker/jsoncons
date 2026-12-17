### jsoncons::cbor::ondemand::cbor_item

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

A cbor_item represents a non-owning view of one complete, structurally 
well-formed CBOR data item, including any leading tags.  Structural 
well-formedness does not imply semantic validity.  Additional validation 
may be performed when accessing a value.  

A cbor_item and any views obtained from it remain valid only while the 
underlying encoded data remains valid and unmodified.  

Member functions prefixed by `get_` retrieve a scalar value or a borrowed 
view without dynamic allocation or copying the encoded payload. These 
functions never throw.  

Member functions prefixed by copy_ copy a logical CBOR value into a 
caller-provided container, first resizing it.  Where applicable, they 
support both contiguous and non-contiguous representations.  These 
functions may propagate exceptions thrown by the destination container's 
resize() member function.  

The following table summarizes the available functions for accessing or copying strings,
byte strings, arrays and maps.

CBOR representation	          | Borrowed access                       | Copying access
------------------------------|---------------------------------------|---------------
Definite-length text string	  | [get_string](get_string.md), [get_u8string](get_string.md) | [copy_string](copy_string.md)
Indefinite-length text string |	[children](children.md)               | [copy_string](copy_string.md)
Definite-length byte string	  | [get_byte_string](get_byte_string.md) | [copy_byte_string](copy_byte_string.md)
Indefinite-length byte string | [children](children.md)               | [copy_byte_string](copy_byte_string.md)
Typed array                   | &mdash;                               | [copy_typed_array](copy_typed_array)
Array                         | [children](children.md)               | [copy_array](copy_array.md)
Map                           | [children](children.md) or [as_map](as_map.md) | [copy_array](copy_array.md)

For arrays and maps, borrowed access is provided through views of their child items, whose values can be accessed individually.
For indefinite-length strings, arrays, and maps, borrowed access is provided through views of their child items, whose values can be accessed individually.

#### Helper types

```cpp
template <typename T>
using access_result = jsoncons::expected<T,jsoncons::cbor::ondemand::access_error>;
```

#### Member types

Type               |Definition
-------------------|------------------------------
`cbor_integer`              |`struct cbor_integer{bool is_negative; std::uint64_t argument;};`
`cbor_bignum`               |`struct cbor_bignum{bool is_negative; jsoncons::span<const std::uint8_t> argument;};`
`cbor_bigdecimal`           |`struct cbor_bigdecimal{std::int64_t exponent; cbor_item mantissa;};`
`cbor_bigdecimal_full_exp`  |`struct cbor_bigdecimal_full_exp{cbor_integer exponent; cbor_item mantissa;};`
`cbor_bigfloat`             |`struct cbor_bigfloat{std::int64_t exponent; cbor_item mantissa;};`
`cbor_bigfloat_full_exp`    |`struct cbor_bigfloat_full_exp{cbor_integer exponent; cbor_item mantissa;};`
`cbor_multi_dim_array`      |`struct cbor_multi_dim_array{array_layout layout; cbor_item shape; cbor_item elements;};`
[child_view](./child_view.md) | A view of the child items of a `cbor_item`.
[map_view](./map_view.md)     | A view of the key-value pairs of a CBOR map.

#### Type discovery

<table border="0">
  <tr>
    <td><code>cbor_major_type major_type() const noexcept</code></td>
    <td>Returns a <a href="../cbor_major_type.md">cbor_major_type</a></td> 
  </tr>
  <tr>
    <td><code>uint8_t additional_info() const noexcept</code></td>
    <td>Returns CBOR additional information.</td> 
  </tr>
  <tr>
    <td><code>cbor_type type() const noexcept</code></td>
    <td>Returns a <a href="cbor_type.md">cbor_type</a>.</td> 
  </tr>
  <tr>
    <td><code>bool is_container() const noexcept</code></td>
    <td>Returns true if array or map, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>bool is_integer() const noexcept</code></td>
    <td>Returns true if unsigned integer or negative integer, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>bool is_floating_point() const noexcept</code></td>
    <td>Returns true if float16 or float32 or float64, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>bool is_typed_array() const noexcept</code></td>
    <td>Returns true if typed array, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>bool is_multi_dim_array() const noexcept</code></td>
    <td>Returns true if multi-dimensional array, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>typed_array_type element_type() const noexcept</code></td>
    <td>Returns a <a href="../typed_array_type.md">typed_array_type</a>.</td> 
  </tr>
  <tr>
    <td><code>uint64_t argument() const noexcept</code></td>
    <td>Returns the decoded CBOR argument, representing an integer argument, string length, array or map size, tag number, simple value, or floating-point bit pattern.</td> 
  </tr>
  <tr>
    <td><code>bool indefinite() const noexcept</code></td>
    <td>Returns true if the item is an indefinite-length byte string, text string, array, or map; otherwise returns false.</td> 
  </tr>
  <tr>
    <td><code>tag_view tags() const noexcept</code></td>
    <td>Returns the leading tag numbers, outermost first.</td> 
  </tr>
  <tr>
    <td><code>reverse_tag_view reverse_tags() const noexcept</code></td>
    <td>Returns the leading tag numbers, innermost first.</td> 
  </tr>
</table>

#### Borrowing access

<table border="0">
  <tr>
    <td><code>access_result&lt;uint64_t&gt; get_uint64() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;uint64_t&gt;</a>.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;int64_t&gt; get_int64() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;int64_t&gt;</a>.</td> 
  </tr> 
  <tr>
    <td><code><a href=get_integer.md>get_integer</a></code></td>
    <td>Accesses a CBOR integer.</td> 
  </tr> 
  <tr>
    <td><code>access_result&lt;bool> get_bool() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;bool&gt;</a>.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;float&gt; get_float() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;float&gt;</a>.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;double> get_double() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;double&gt;</a>.</td> 
  </tr>
  <tr>
    <td><code>get_string<br>get_u8string</code></td>
    <td>Returns a borrowed view of a definite-length CBOR text string.</td> 
  </tr>
  <tr>
    <td><code>get_byte_string</code></td>
    <td>Returns a borrowed view of a definite-length CBOR byte string.</td> 
  </tr>
  <tr>
    <td><a href=get_bignum.md>get_bignum</a></td>
    <td>Access a CBOR bignum.</td> 
  </tr>
  <tr>
    <td><a href=get_bigdecimal.md>get_bigdecimal<br/>get_bigdecimal_full_exp</a></td>
    <td>Accesses a CBOR big decimal value.</td> 
  </tr>
  <tr>
    <td><a href=get_bigfloat.md>get_bigfloat<br/>get_bigfloat_full_exp</a></td>
    <td>Accesses a CBOR big float value.</td> 
  </tr>
  <tr>
    <td><a href=get_multi_dim_array.md>get_multi_dim_array</a></td>
    <td>Returns a multi-dimensional array.</td> 
  </tr>
</table>

#### Copying access

<table border="0">
  <tr>
    <td><a href=copy_string.md>copy_string</a></td>
    <td>Copies a CBOR text string into a caller-provided resizeable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_byte_string.md>copy_byte_string</a></td>
    <td>Copies a CBOR byte string into a caller-provided resizeable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_typed_array.md>copy_typed_array</a></td>
    <td>Copies a CBOR typed array into a caller-provided resizeable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_array.md>copy_array</a></td>
    <td>Copies a CBOR array into a caller-provided back insertable container.</td> 
  </tr>
</table>

#### Child views

<table border="0">
  <tr>
    <td><a href=children.md>children</a></td>
    <td>A view of the child items of a CBOR data item.</td> 
  </tr>
  <tr>
    <td><a href=as_map.md>as_map</a></td>
    <td>A view of the key-value pairs of a CBOR map.</td> 
  </tr>
</table>

### Examples

#### Try to access indefinite length byte string

```cpp

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <iostream>
#include <vector>

int main()
{
    std::vector<uint8_t> data = {
        0x5F,                   // Start indefinite-length byte string
        0x42, 0x01, 0x02,       // Chunk 1: 2 bytes
        0x43, 0x03, 0x04, 0x05, // Chunk 2: 3 bytes
        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    // An indefinite-length byte string cannot be accessed 
    // through a zero-copy view.
    if (auto bstr_result = item.get_byte_string(); bstr_result)
    {
        std::cout << "(1) " << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << "(1) " << bstr_result.error().message() << "\n";
    }
    std::cout << "\n";

    // copy_byte_string concatenates the chunks.
    std::vector<uint8_t> buf;
    if (auto bstr_result = item.copy_byte_string(buf); bstr_result)
    {
        std::cout << "(2) " << jsoncons::byte_string_view(buf) << "\n";
    }
    else
    {
        std::cout << "(2) " << bstr_result.error().message() << "\n";
    }
}
```
Output:

```
(1) Indefinite length

(2) 01 02 03 04 05
```

#### Try to access indefinite length string containing invalid UTF-8

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <vector>
#include <string>

int main()
{
    std::vector<uint8_t> data = {
        0x7F,             // Indefinite-length CBOR text string
        0x62, 0x61, 0xC3, // Chunk 1: 'a' + first byte of UTF-8 sequence
        0x62, 0xA9, 0x62, // Chunk 2: second byte of UTF-8 sequence + 'b'
        0xFF              // Break
    };

    auto item = cbor::ondemand::read_item(data);
    if (!item)
    {
        return 1;
    }
    std::string buf;
    if (auto str = (*item).get_string(buf); str)
    {
        std::cout << buf << "\n";
    }
    else
    {
        std::cout << str.error().message() << "\n";
    }
    return 0;
}
```
Output:

```
Invalid UTF-8
```

