### jsoncons::cbor::ondemand::reverse_tag_view

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

A reverse_tag_view provides access to the tags associated with a cbor_item in reverse encoding order (innermost tag first).

#### Member types

Member type                         |Definition
------------------------------------|------------------------------
value_type                        | uint64_t
reference                         | uint64_t
iterator|A [LegacyInputIterator](https://en.cppreference.com/cpp/named_req/InputIterator) to value_type
const_iterator|iterator

#### Accessors

<table border="0">
  <tr>
    <td><code>iterator begin() const noexcept</code></td>
    <td>Returns an iterator to the beginning.</td> 
  </tr>
  <tr>
    <td><code>iterator end() const noexcept</code></td>
    <td>Returns an iterator to the end.</td> 
  </tr>
  <tr>
    <td><code>bool empty() const noexcept</code></td>
    <td>Checks whether the view is empty.</td> 
  </tr>
  <tr>
    <td><code>uint64_t front() const noexcept</code></td>
    <td>Returns the innermost tag if the view is nonempty, or <a href="../no_tag.md">cbor::no_tag</a> otherwise.</td> 
  </tr>
</table>

#### See also

[tag_view](tag_view.md)

### Example

#### Reverse tags example

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
        0xD9, 0xD9, 0xF7,                   // Tag 55799: Self-described CBOR
        0xD6,                               // Tag 22: Expected base64 conversion
        0xD8, 0x18,                         // Tag 24: Encoded CBOR data item
        0x46,                               // Byte string, 6 bytes
        0x65,                               // Embedded text string, 5 bytes
        0x48, 0x65, 0x6C, 0x6C, 0x6F        // "Hello"
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::cout << "(1) ";
    std::size_t i = 0;
    for (auto tag : item.reverse_tags())
    {
        if (i++)
        {
            std::cout << ", ";
        }
        std::cout << tag;
    }

    std::cout << "\n\n(2) " << item.reverse_tags().front() << "\n";
}
```

Output:
```
(1) 24, 22, 55799

(2) 24
```

