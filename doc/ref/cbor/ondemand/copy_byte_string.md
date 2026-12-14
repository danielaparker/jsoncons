### jsoncons::cbor::ondemand::cbor_item::copy_byte_string

```cpp
template <typename ResizableBytes>
access_result<void> copy_byte_string(ResizableBytes& dest) const;
```

Copies the contents of a definite-length or indefinite-length CBOR byte string into the destination container, 
resizing it as necessary. 

#### Return value

An `access_result<void>` indicating success or containing an unexpected value of type [access_error](access_error.md).

#### Type requirements

<table border="0">
  <tr>
    <td style="vertical-align: top;"><code>ResizableBytes</code></td>
    <td>A type that provides mutable, contiguous storage for a variable
    number of elements. It must have member types <code>value_type</code>
    and <code>size_type</code> and provide the following member functions
    with the usual semantics:
    <ul>
      <li><code>data()</code>, returning <code>value_type*</code></li>
      <li><code>size()</code>, returning <code>size_type</code></li>
      <li><code>resize(size_type)</code></li>
    </ul>
    <code>sizeof(value_type)</code> must equal <code>sizeof(char)</code>.
    The standard container <code>std::vector<uint8_t></code> satisfies these requirements.
    </td>
  </tr>
</table>

### Exceptions

Any exceptions thrown by `resize()`.

### Examples

#### Copy a CBOR indefinite-length text string into a std::vector<utf8_t>

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
        0x5F,                   // Start indefinite-length byte string
        0x42, 0x01, 0x02,       // Chunk 1: 2 bytes
        0x43, 0x03, 0x04, 0x05, // Chunk 2: 3 bytes
        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    assert (item_result);

    // indefinite-length, get_byte_string doesn't work
    if (auto bstr_result = (*item_result).get_byte_string(); bstr_result)
    {
        std::cout << "(1) " << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << "(1) " << bstr_result.error().message() << "\n";
    }
    std::cout << "\n";

    // but copy_byte_string does
    std::vector<uint8_t> buf;
    if (auto bstr_result = (*item_result).copy_byte_string(buf); bstr_result)
    {
        std::cout << "(2) " << jsoncons::byte_string_view(buf) << "\n";
    }
    else
    {
        std::cout << "(2) " << bstr_result.error().message() << "\n";
    }
    return 0;
}
```
Output:
```
(1) A zero-copy view cannot be returned

(2) 01 02 03 04 05
```

