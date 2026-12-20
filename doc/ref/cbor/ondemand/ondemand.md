### jsoncons::cbor::ondemand

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

The cbor::ondemand API provides in-place access to encoded [Concise Binary Object 
Representation (CBOR)](https://www.rfc-editor.org/info/rfc8949/) data without 
copying the encoded data or building an intermediate data structure. Scanning 
validates the structure of a CBOR item and returns a [cbor_item](cbor_item.md) 
that provides on-demand access to its contents.

The API allows you to:

- Extract scalar values of types such as `double`, `uint64_t`, and `bool`.
- Obtain borrowed views of definite-length text strings and byte strings.
- Iterate over the child items of arrays, maps, and indefinite-length strings.
- Look up map entries by string or integer keys.
- Copy text strings, byte strings, and arrays of numeric values into caller-provided containers.
- Copy CBOR typed arrays into caller-provided containers and obtain borrowed views
of CBOR multi-dimensional arrays ([RFC 8746](https://www.rfc-editor.org/info/rfc8746/)).

### Classes

<table border="0">
  <tr>
    <td><a href="cbor_item.md">cbor_item</a></td>
    <td>Represents one complete, structurally valid encoding.</td> 
  </tr>
</table>
 
### Functions

<table border="0">
  <tr>
    <td><a href="read_item.md">read_item</br>read_sequence</a></td>
    <td>Returns a CBOR item or sequence of items.</td> 
  </tr>
  <tr>
    <td><a href="diagnostic_notation.md">diagnostic_notation</a></td>
    <td>Produces the CBOR diagnostic notation for an item.</td> 
  </tr>
</table>

### Example

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <vector>

namespace cbor = jsoncons::cbor;

int main()
{
    // {"id": 42, "scores": [1, 2]}
    const std::vector<uint8_t> data = {
        0xa2,
        0x62, 'i', 'd', 0x18, 0x2a,
        0x66, 's', 'c', 'o', 'r', 'e', 's', 0x82, 0x01, 0x02
    };

    auto item_result = cbor::ondemand::read_item(
        jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << "error " << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    bool is_key = true;
    jsoncons::string_view key;
    for (const auto child : item.children())
    {
        if (is_key)
        {
            auto result = child.get_string();
            if (!result)
            {
                std::cout << result.error().message() << "\n";
                return 1;
            }
            key = *result;
        }
        else if (child.is_array())
        {
            std::cout << key << ":";
            for (const auto element : child.children())
            {
                auto result = element.get_uint64();
                if (!result)
                {
                    std::cout << result.error().message() << "\n";
                    return 1;
                }
                std::cout << " " << *result;
            }
            std::cout << "\n";
        }
        else
        {
            auto result = child.get_uint64();
            if (!result)
            {
                std::cout << result.error().message() << "\n";
                return 1;
            }
            std::cout << key << ": " << *result << "\n";
        }
        is_key = !is_key;
    }
}
```

Output:

```
id: 42
scores: 1 2
```
