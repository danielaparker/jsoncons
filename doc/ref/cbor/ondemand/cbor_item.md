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

The following table summarizes the available functions for accessing or copying strings and arrays.

CBOR representation	          | Zero-copy payload access | Copying access
------------------------------|--------------------------|---------------
Definite-length text string	  | get_string               | [copy_string](copy_string.md)
Indefinite-length text string |	&mdash;     	         | [copy_string](copy_string.md)
Definite-length byte string	  | get_byte_string          | [copy_byte_string](copy_byte_string.md)
Indefinite-length byte string | &mdash;     	         | [copy_byte_string](copy_byte_string.md)
Definite length typed array   | &mdash;                  | [copy_typed_array](copy_typed_array)
Indefinite length typed array | &mdash;                  | [copy_typed_array](copy_typed_array)
Array                         | &mdash;                  | [copy_array](copy_array.md)

Arrays can also be traversed without copying using [children](children.md).

#### Helper types

```cpp
template <typename T>
using access_result = jsoncons::expected<T,jsoncons::cbor::ondemand::access_error>;

struct cbor_item::cbor_integer
{
    bool is_negative;
    std::uint64_t argument;
};

struct cbor_item::cbor_bignum
{
    bool is_negative;
    jsoncons::span<const uint8_t> argument;
};

struct cbor_item::cbor_bigdecimal
{
    cbor_integer exponent;
    cbor_item mantissa;
};

struct cbor_item::cbor_bigdecimal_int64_exp
{
    std::int64_t exponent;
    cbor_item mantissa;
};

struct cbor_item::cbor_bigfloat
{
    cbor_integer exponent;
    cbor_item mantissa;
};

struct cbor_item::cbor_bigfloat_int64_exp
{
    std::int64_t exponent;
    cbor_item mantissa;
};

struct cbor_item::cbor_multi_dim_array
{
    array_layout layout;
    cbor_item shape;
    cbor_item elements;
};
```

Member type    |Definition
---------------|------------------------------
[child_view](./child_view.md)  | A view of a cbor_item as a list of child items  
[map_view](./map_view.md)      | A view of a cbor_item as a list of key-value pairs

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
    <td>Returns an integer's value, a string's length, a container's count,
or a simple value's number (the bit pattern of a float).</td> 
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
    <td><code>access_result&lt;double> get_double() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;double&gt;</a>.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;jsoncons::string_view> get_string() const noexcept</code></td>
    <td>Returns a borrowed view of a definite-length CBOR text string. Validates UTF-8 if not already validated. 
    On success, the returned view is guaranteed to contain valid UTF-8.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;jsoncons::u8string_view> get_u8string() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;jsoncons::u8string_view&gt;</a> 
    guaranteed to contain valid UTF-8. This function participates in overload resolution 
    only if <code>__cpp_char8_t</code> is defined.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;jsoncons::span&lt;const uint8_t&gt;> get_byte_string() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;jsoncons::span&lt;const uint8_t&gt;&gt;</a>.</td> 
  </tr>
  <tr>
    <td><a href=get_bignum.md>get_bignum</a></td>
    <td>Access a CBOR bignum.</td> 
  </tr>
  <tr>
    <td><a href=get_bigdecimal.md>get_bigdecimal<br/>get_bigdecimal_int64_exp</a></td>
    <td>Accesses a CBOR big decimal value.</td> 
  </tr>
  <tr>
    <td><a href=get_bigfloat.md>get_bigfloat<br/>get_bigfloat_int64_exp</a></td>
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

    auto item = cbor::ondemand::read_item(data);
    if (!item)
    {
        return 1;
    }
    if (auto bstr = (*item).get_byte_string(); bstr)
    {
        std::cout << "(1) ";
        jsoncons::print_bytes(*bstr, std::cout);
        std::cout << "\n";
    }
    else
    {
        std::cout << "(1) " << bstr.error().message() << "\n";
    }
    std::cout << "\n";

    std::vector<uint8_t> buf;
    if (auto bstr = (*item).get_byte_string(buf); bstr)
    {
        std::cout << "(2) ";
        jsoncons::print_bytes(buf, std::cout);
        std::cout << "\n";
    }
    else
    {
        std::cout << "(2) " << bstr.error().message() << "\n";
    }
    return 0;
}
```
Output:

```
(1) Indefinite length

(2) 01 02 03 04 05
```

#### Try to access definite length string containing invalid UTF-8

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <vector>
#include <string>

int main()
{
    std::vector<uint8_t> data = {
        0x63,             // CBOR text string, length 3
        0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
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

