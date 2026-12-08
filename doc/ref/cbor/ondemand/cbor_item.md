### jsoncons::cbor::ondemand::cbor_item

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

An `cbor_item` is one complete, structurally valid encoding. 

#### Helper types

template <typename T>
using access_result = jsoncons::expected<T,jsoncons::cbor::access_error>;

struct cbor_item::cbor_integer
{
    bool is_negative{false};
    std::uint64_t argument{0};
};

struct cbor_item::cbor_bignum
{
    bool is_negative{false};
    jsoncons::span<const uint8_t> argument;
};

struct cbor_item::cbor_bigdecimal_int64_exp
{
    std::int64_t exponent{};
    cbor_item mantissa;
};

struct cbor_item::cbor_bigfloat_int64_exp
{
    std::int64_t exponent{};
    cbor_item mantissa;
};

class cbor_item::child_view
{
public:
    map_iterator begin() const;
    map_iterator end() const noexcept;
    bool empty() const noexcept;
};

class cbor_item::map_view
{
public:
    map_iterator begin() const;
    map_iterator end() const noexcept;
    bool empty() const noexcept;
    access_result<cbor_item> at(const char* key) const noexcept;
    template <typename StringViewLike>
    access_result<cbor_item> at(StringViewLike key) const noexcept;
    template <typename UnsignedInteger>
    access_result<cbor_item> at(UnsignedInteger key) const noexcept;
    cbor_item::map_view::iterator find(const char* key) const noexcept;
    template <typename StringViewLike>
    cbor_item::map_view::iterator find(StringViewLike key) const noexcept;
    template <typename UnsignedInteger>
    cbor_item::map_view::iterator find find(UnsignedInteger key) const noexcept;
};

class cbor_item::array_view
{
public:
    map_iterator begin() const;
    map_iterator end() const noexcept;
    bool empty() const noexcept;
    access_result<cbor_item> at(UnsignedInteger key) const noexcept;
};

#### Accessors

<table border="0">
  <tr>
    <td><code>cbor_major_type major_type() const noexcept</code></td>
    <td>Returns a <a href="../cbor_major_type.md">cbor_major_type</></td> 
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
    <td><code>uint64_t argument() const noexcept</code></td>
    <td>Returns integer's value, a string's length, a container's count,
or a simple value's number (the bit pattern of a float).</td> 
  </tr>
  <tr>
    <td><code>bool indefinite() const noexcept</code></td>
    <td>Returns true if a byte string or text string has indefinite length, otherwise false.</td> 
  </tr>
  <tr>
    <td><code>tag_view tags() const noexcept</code></td>
    <td>Returns the the leading tag numbers, outermost first.</td> 
  </tr>
  <tr>
    <td><code>reverse_tag_view reverse_tags() const noexcept</code></td>
    <td>Returns the the leading tag numbers, innermost first.</td> 
  </tr>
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
    <td>Validates UTF-8 if not already validated. Returns an <a href="access_result.md">access_result&lt;jsoncons::string_view&gt;</a>
    guaranteed to contain valid UTF-8.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;jsoncons::u8string_view> get_u8string() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;jsoncons::string_view&gt;</a> 
    guaranteed to contain valid UTF-8. This function participates in overload resolution 
    only if **__cpp_char8_t** is defined.</td> 
  </tr>
  <tr>
    <td><code>access_result&lt;jsoncons::span&lt;const uint8_t&gt;> get_byte_string() const noexcept</code></td>
    <td>Returns an <a href="access_result.md">access_result&lt;jsoncons::span&lt;const uint8_t&gt;&gt;</a>.</td> 
  </tr>
  <tr>
    <td><a href=get_bignum.md">get_bignum</a></td>
    <td>Access a CBOR bignum.</td> 
  </tr>
  <tr>
    <td><a href=get_bigdecimal.md">get_bigdecimal<br/>get_bigdecimal_int64_exp</a></td>
    <td>Acceses a CBOR big decimal value.</td> 
  </tr>
  <tr>
    <td><a href=get_bigfloat.md">get_bigfloat<br/>get_bigfloat_int64_exp</a></td>
    <td>Acceses a CBOR big float value.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename StringLike&gt;<br/> access_result&lt;void> get(StringLike& buffer) const</code></td>
    <td>Copying get_string overload guaranteed to produce valid UTF-8, assembles
indefinite-length strings into the provided string buffer.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename ByteContainer&gt;<br/>access_result&lt;void> get(ByteContainer& buffer) const</code></td>
    <td>Copying get_byte_string overload, assembles
indefinite-length strings into the provided byte string buffer.</td> 
  </tr>
  <tr>
    <td><a href=chldren.md">children</a></td>
    <td>Returns a child view of the cbor item.</td> 
  </tr>
  <tr>
    <td><a href=as_map.md">as_map</a></td>
    <td>Returns a map view of the cbor item.</td> 
  </tr>
  <tr>
    <td><a href=as_array.md">as_array</a></td>
    <td>Returns an array view of the cbor item.</td> 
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

