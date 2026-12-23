### jsoncons::cbor::ondemand::cbor_item::copy_string

```cpp
template <typename ResizableChars>
access_result<void> copy_string(ResizableChars& dest) const;
```

Copies the contents of a definite-length or indefinite-length CBOR text 
string into the destination container, resizing it as necessary.  For an 
indefinite-length text string, the contents of the chunks are 
concatenated.  

This function does not perform UTF-8 validation.  If UTF-8 validation was 
disabled when reading the CBOR data, the destination may contain invalid 
UTF-8.  

#### Return value

An `access_result<void>` indicating success or containing an unexpected value of type [access_error](access_error.md).

If an unexpected value is returned, `dest` is unchanged.

#### Type requirements

<table border="0">
  <tr>
    <td style="vertical-align: top;"><code>ResizableChars</code></td>
    <td>A type that provides mutable, contiguous storage for a variable 
    number of characters. It must have member types <code>value_type</code> and 
    <code>size_type</code> and support the following operations with the usual 
    semantics:
    <ul>
      <li><code>dest.size()</code>, returning <code>size_type</code></li>
      <li><code>dest.resize(n)</code>, where <code>n</code> is of type <code>size_type</code></li>
      <li><code>&amp;dest[0]</code>, yielding a pointer of type <code>value_type*</code> to the first character when <code>dest</code> is nonempty</li>
    </ul>
    <code>sizeof(value_type)</code> must equal <code>sizeof(char)</code>.
    The standard containers <code>std::string</code> (since C++11), <code>std::vector&lt;char&gt;</code>,
    <code>std::u8string</code> (since C++20) and <code>std::vector&lt;char8_t&gt;</code> (since C++20) 
    satisfy these requirements.
    </td>
  </tr>
</table>

#### Exceptions

Any exceptions thrown by `resize()`. If `resize()` throws, `dest` is unchanged.

### Examples

#### Copy an indefinite-length CBOR text string into a std::string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <string>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
        0x7F,                               // Start indefinite-length text string

        0x65,                               // Chunk 1: length 5
        0x48, 0x65, 0x6C, 0x6C, 0x6F,       // "Hello"

        0x61,                               // Chunk 2: length 1
        0x20,                               // " "

        0x65,                               // Chunk 3: length 5
        0x57, 0x6F, 0x72, 0x6C, 0x64,       // "World"

        0xFF                                // Break marker
    };

    auto item_result = cbor::ondemand::read_item(data);
    assert(item_result);
    auto item = *item_result;

    assert(item.major_type() == cbor::cbor_major_type::text_string);
    assert(item.indefinite());
    std::string buf;
    if (auto str_result = item.copy_string(buf); str_result)
    {
        std::cout << buf << "\n";
    }
    else
    {
        std::cout << str_result.error().message() << "\n";
    }
    return 0;
}
```
Output:
```
Hello World
```

#### Reject a UTF-8 sequence spanning chunk boundaries

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
{
    // The concatenated bytes form valid UTF-8, 
    // but the individual chunks do not.
    std::vector<uint8_t> data = {
        0x7F,             // Indefinite-length CBOR text string
        0x62, 0x61, 0xC3, // Chunk 1: 'a' + first byte of UTF-8 sequence
        0x62, 0xA9, 0x62, // Chunk 2: second byte of UTF-8 sequence + 'b'
        0xFF              // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
}
```
Output:
```
Illegal UTF-8 encoding in text string at position 2
```

#### Retrieve a tagged uri string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <string>
#include <iostream>

namespace cbor = jsoncons::cbor;

int main()
{
    // 32((_ "https://", "example.com"))
    const std::vector<uint8_t> data = {
        0xD8, 0x20, // Tag 32 (URI)
        0x7F,       // Indefinite-length text string
        0x68,       // Text string, length 8
        'h', 't', 't', 'p', 's', ':', '/', '/',
        0x6B,       // Text string, length 11
        'e', 'x', 'a', 'm', 'p', 'l', 'e', '.', 'c', 'o', 'm',
        0xFF        // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }

    auto item = *item_result;

    if (item.reverse_tags().front() == cbor::cbor_tag::uri)
    {
        std::string s;
        auto result = item.copy_string(s);
        if (!result)
        {
            std::cout << result.error().message() << "\n";
            return 1;
        }

        std::cout << "URI: " << s << "\n";
    }
}
```
Output:
```
URI: https://example.com
```

