### jsoncons::cbor::ondemand::cbor_item

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

A `cbor_item` represents a non-owning view of one complete, structurally 
well-formed CBOR data item, including any leading tags.  Structural 
well-formedness does not imply semantic validity.  Additional validation 
may be performed when accessing a value.  

A `cbor_item` and any views obtained from it remain valid only while the 
underlying encoded data remains valid and unmodified.  

A `cbor_item` provides access to both the underlying CBOR representation and 
the logical type of the item.  The logical type, returned by `type()`, is 
determined from the CBOR major type, additional information, and 
[recognized tags](../cbor_tag.md).  

Member functions prefixed by `get_` retrieve a scalar value or a borrowed 
view without dynamic allocation or copying the encoded payload. These 
functions never throw.  

Member functions prefixed by `copy_` copy a logical CBOR value into a 
caller-provided container, replacing its previous contents.  These 
functions may propagate exceptions thrown by operations on the destination 
container.  

The following table summarizes the available functions for accessing or copying strings,
byte strings, arrays and maps.

CBOR representation	          | Borrowed access                       | Copying access
------------------------------|---------------------------------------|---------------
Definite-length text string	  | [get_string](get_string.md), [get_u8string](get_string.md) | [copy_string](copy_string.md)
Indefinite-length text string |	[children](children.md)               | [copy_string](copy_string.md)
Definite-length byte string	  | [get_byte_string](get_byte_string.md) | [copy_byte_string](copy_byte_string.md)
Indefinite-length byte string | [children](children.md)               | [copy_byte_string](copy_byte_string.md)
Typed array                   | &mdash;                               | [copy_typed_array](copy_typed_array.md)
Array                         | [children](children.md)               | [copy_array](copy_array.md)
Map                           | [children](children.md) or [as_map](as_map.md) | &mdash; 

For indefinite-length strings, arrays, and maps, borrowed access is 
provided through views of their child items, allowing individual values to 
be accessed without copying the encoded payload.  

#### Helper types

```cpp
template <typename T>
using access_result = jsoncons::expected<T,jsoncons::cbor::ondemand::access_error>;
```

#### Member types

Type               |Definition
-------------------|------------------------------
`full_integer`              |`struct full_integer{bool is_negative; std::uint64_t argument;};`
`bignum`               |`struct bignum{bool is_negative; jsoncons::span<const std::uint8_t> argument;};`
`decimal_fraction`     |`struct decimal_fraction{std::int64_t exponent; `cbor_item` mantissa;};`
`decimal_fraction_full_exp`  |`struct decimal_fraction_full_exp{full_integer exponent; `cbor_item` mantissa;};`
`bigfloat`             |`struct bigfloat{std::int64_t exponent; `cbor_item` mantissa;};`
`bigfloat_full_exp`    |`struct bigfloat_full_exp{full_integer exponent; `cbor_item` mantissa;};`
`multi_array`          |`struct multi_array{array_layout layout; `cbor_item` shape; `cbor_item` elements;};`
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
    <td>Checks whether the item is an array or map.</td> 
  </tr>
  <tr>
    <td><code>bool is_array() const noexcept</code></td>
    <td>Checks whether the item is an array.</td> 
  </tr>
  <tr>
    <td><code>bool is_map() const noexcept</code></td>
    <td>Checks whether the item is a map.</td> 
  </tr>
  <tr>
    <td><code>bool is_integer() const noexcept</code></td>
    <td>Checks whether the item is an unsigned integer or negative integer.</td> 
  </tr>
  <tr>
    <td><code>bool is_floating_point() const noexcept</code></td>
    <td>Checks whether the item is a float16, float32, or float64.</td> 
  </tr>
  <tr>
    <td><code>bool is_typed_array() const noexcept</code></td>
    <td>Checks whether the item is a CBOR typed array.</td> 
  </tr>
  <tr>
    <td><code>bool is_multi_dim_array() const noexcept</code></td>
    <td>Checks whether the item is a multi-dimensional array.</td> 
  </tr>
  <tr>
    <td><code>typed_array_type element_type() const noexcept</code></td>
    <td>Returns the <a href="../typed_array_type.md">element type</a> of a CBOR typed array.</td> 
  </tr>
  <tr>
    <td><code><a href=argument.md>argument</a></code></td>
    <td>Returns the decoded CBOR argument associated with the item's major type.</td> 
  </tr>
  <tr>
    <td><code>bool indefinite() const noexcept</code></td>
    <td>Checks whether the item is an indefinite-length byte string, text string, array, or map..</td> 
  </tr>
  <tr>
    <td><code>tag_view tags() const noexcept</code></td>
    <td>Returns a <a href="tag_view.md">tag_view</a> of the item's tags
      in encoding order (outermost tag first).</td> 
  </tr>
  <tr>
    <td><code>reverse_tag_view reverse_tags() const noexcept</code></td>
    <td>Returns a <a href="reverse_tag_view.md">view</a> of the item's tags
      in reverse encoding order (innermost tag first).</td> 
  </tr>
</table>

#### Borrowed access

<table border="0">
  <tr>
    <td><code>access_result&lt;uint64_t&gt; get_uint64() const noexcept</code></td>
    <td>Retrieves an integer value as a uint64_t.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;int64_t&gt; get_int64() const noexcept</code></td>
    <td>Retrieves an integer value as an int64_t.</td> 
  </tr> 
  <tr>
    <td><code><a href=get_full_integer.md>get_full_integer</a></code></td>
    <td>Retrieves a CBOR integer in its full range.</td> 
  </tr> 
  <tr>
    <td><code>access_result&lt;bool> get_bool() const noexcept</code></td>
    <td>Retrieves a boolean value.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;float&gt; get_float() const noexcept</code></td>
    <td>Retrieves a floating-point value as a float.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;double> get_double() const noexcept</code></td>
    <td>Retrieves a floating-point value as a double.</td> 
  </tr>
  <tr>
    <td><code>get_string</code><br/><code>get_u8string</code></td>
    <td>Retrieves a borrowed view of a definite-length CBOR text string.</td> 
  </tr>
  <tr>
    <td><code>get_byte_string</code></td>
    <td>Retrieves a borrowed view of a definite-length CBOR byte string.</td> 
  </tr>
  <tr>
    <td><a href=get_bignum.md>get_bignum</a></td>
    <td>Retrieves a CBOR bignum.</td> 
  </tr>
  <tr>
    <td><a href=get_decimal_fraction.md>get_decimal_fraction<br/>get_decimal_fraction_full_exp</a></td>
    <td>Retrieves a CBOR big decimal value.</td> 
  </tr>
  <tr>
    <td><a href=get_bigfloat.md>get_bigfloat<br/>get_bigfloat_full_exp</a></td>
    <td>Retrieves a CBOR big float value.</td> 
  </tr>
  <tr>
    <td><a href=get_multi_array.md>get_multi_array</a></td>
    <td>Retrieves a CBOR multi-dimensional array.</td> 
  </tr>
</table>

#### Copying access

<table border="0">
  <tr>
    <td><a href=copy_string.md>copy_string</a></td>
    <td>Copies a CBOR text string into a caller-provided resizable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_byte_string.md>copy_byte_string</a></td>
    <td>Copies a CBOR byte string into a caller-provided resizable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_typed_array.md>copy_typed_array</a></td>
    <td>Copies a CBOR typed array into a caller-provided resizable container.</td> 
  </tr>
  <tr>
    <td><a href=copy_array.md>copy_array</a></td>
    <td>Copies the numeric elements of a CBOR array into a caller-provided back-insertable container.</td> 
  </tr>
</table>

#### Child views

<table border="0">
  <tr>
    <td><a href=children.md>children</a></td>
    <td>Returns a view of the child items of a CBOR data item.</td> 
  </tr>
  <tr>
    <td><a href=as_map.md>as_map</a></td>
    <td>Returns a view of the key-value pairs of a CBOR map.</td> 
  </tr>
</table>

#### Non-member functions

<table border="0">
  <tr>
    <td><a href="validate_utf8.md">validate_utf8</a></td>
    <td>Validates the UTF-8 encoding of a CBOR text string.</td> 
  </tr>
</table>

### Examples

#### Iterate over an array of integers

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <vector>

int main()
{
    const std::vector<uint8_t> data = {
        0x83,             // Array with 3 elements
        0x01,             // 1
        0x02,             // 2
        0x03              // 3
    };

    auto result = cbor::ondemand::read_item(
        jsoncons::span<const uint8_t>(data));

    if (!result)
    {
        std::cout << result.error().message() << "\n";
        return 1;
    }

    for (auto child : result->children())
    {
        auto value = child.get_int64();
        if (value)
        {
            std::cout << *value << "\n";
        }
    }
}
```
Output:
```
1
2
3
```

#### Access elements of a heterogeneous array

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <string>
#include <vector>
#include <iostream>
#include <cassert>

void print_element(const cbor::ondemand::cbor_item& item)
{
    switch (item.type())
    {
        case cbor::ondemand::cbor_type::unsigned_integer:
        case cbor::ondemand::cbor_type::negative_integer:
        {
            auto result = item.get_int64();
            if (result)
            {
                std::cout << *result << "\n";
            }
            else
            {
                auto val_result= item.get_full_integer();
                if (val_result)
                {
                    auto val = *val_result;
                    if (val.is_negative)
                    {
                        jsoncons::int128 temp = -1 - jsoncons::int128(val.argument);
                        std::cout << temp << "\n";
                    }
                    else
                    {
                        std::cout << val.argument << "\n";
                    }
                }
            }
            break;
        }
        case cbor::ondemand::cbor_type::float16:
        case cbor::ondemand::cbor_type::float32:
        case cbor::ondemand::cbor_type::float64:
        {
            auto val_result = item.get_double();
            if (val_result)
            {
                std::cout << *val_result << "\n";
            }
            else
            {
                std::cout << val_result.error().message() << "\n";
            }
            break;
        }
        case cbor::ondemand::cbor_type::boolean:
        {
            auto val_result = item.get_bool();
            if (val_result)
            {
                std::cout << std::boolalpha << *val_result << "\n";
            }
            else
            {
                std::cout << val_result.error().message() << "\n";
            }
            break;
        }
        case cbor::ondemand::cbor_type::text_string:
        {
            if (item.indefinite())
            {
                std::string buf;
                auto result = item.copy_string(buf);
                if (result)
                {
                    std::cout << buf << "\n";
                }
                else
                {
                    std::cout << result.error().message() << "\n";
                }
            }
            else
            {
                auto result = item.get_string();
                if (result)
                {
                    std::cout << *result << "\n";
                }
                else
                {
                    std::cout << result.error().message() << "\n";
                }
            }
        }
        default:
            std::cout << "Unsupported type\n";
            break;
    }
}

int main()
{
    const std::vector<uint8_t> data = {
        0x89,                         // Array with 9 elements

        // Definite-length text string: "Hello"
        0x65, 0x48, 0x65, 0x6C, 0x6C, 0x6F,

        // Indefinite-length text string: "Hello world"
        0x7F,
        0x65, 0x48, 0x65, 0x6C, 0x6C, 0x6F,
        0x66, 0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64,
        0xFF,

        // Unsigned integer: 42
        0x18, 0x2A,

        // Negative integer: -42
        0x38, 0x29,

        // Negative integer: -9223372036854775809 (outside int64_t range)
        0x3B, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Half-precision floating-point value: 1.5
        0xF9, 0x3E, 0x00,

        // Single-precision floating-point value: -2.25
        0xFA, 0xC0, 0x10, 0x00, 0x00,

        // Double-precision floating-point value: 3.125
        0xFB, 0x40, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Boolean: true
        0xF5
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    assert(item.is_array());

    for (auto child : item.children())
    {
        print_element(child);
    }
}
```
Output:

```
Hello
Hello world
42
-42
-9223372036854775809
1.5
-2.25
3.125
true
```

