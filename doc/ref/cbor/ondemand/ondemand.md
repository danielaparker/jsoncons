### jsoncons::cbor::ondemand

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

The cbor::ondemand API provides in-place access to encoded [Concise Binary Object 
Representation (CBOR)](https://www.rfc-editor.org/info/rfc8949/) data without 
copying the encoded data or building an intermediate data structure. Reading 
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
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>
#include <iostream>

namespace cbor = jsoncons::cbor;

int main()
{
    const std::vector<uint8_t> data = {
        0x87,                         // Array with 7 elements

        // Unsigned integer: 42
        0x18, 0x2A,

        // Negative integer: -42
        0x38, 0x29,

        // Byte string with tag 22
        0xD6, 0x43, 0x01, 0x02, 0x03,

        // Date/time string with tag 0
        0xC0, 0x74,
        '2', '0', '2', '6', '-', '1', '2', '-', '2', '1',
        'T', '1', '2', ':', '0', '0', ':', '0', '0', 'Z',

        // Double-precision floating-point value: 3.125
        0xFB, 0x40, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Boolean: true
        0xF5,

        // Array containing [1, 2, 3]
        0x83, 0x01, 0x02, 0x03
    };

    auto item_result = cbor::ondemand::read_item(
        jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << "error " << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    for (const auto child : item.children())
    {
        auto notation_result = diagnostic_notation(child);
        if (!notation_result)
        {
            std::cout << notation_result.error().message() << "\n";
            return 1;
        }
        std::cout << *notation_result << "\n";
    }
}
```

Output:

```
42
-42
22(h'010203')
0("2026-12-21T12:00:00Z")
3.125_3
true
[1, 2, 3]
```
