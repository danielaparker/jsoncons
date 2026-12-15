### jsoncons::cbor::ondemand::cbor_item::copy_byte_string

```cpp
template <typename ResizableBytes>
access_result<void> copy_byte_string(ResizableBytes& dest) const;
```

Copies the contents of a definite-length or indefinite-length CBOR byte string into the destination container, 
resizing it as necessary. For indefinite-length byte strings, the contents of the chunks are concatenated.

#### Return value

An `access_result<void>` indicating success or containing an unexpected value of type [access_error](access_error.md).

If an unexpected value is returned, `dest` is unchanged.

#### Type requirements

<table border="0">
  <tr>
    <td style="vertical-align: top;"><code>ResizableBytes</code></td>
    <td>A type that provides mutable, contiguous storage for a variable
    number of bytes. It must have member types <code>value_type</code>
    and <code>size_type</code> and support the following operations
    with the usual semantics:
    <ul>
      <li><code>dest.size()</code>, returning <code>size_type</code></li>
      <li><code>dest.resize(n)</code>, where <code>n</code> is of type
      <code>size_type</code></li>
      <li><code>dest.data()</code>, returning <code>value_type*</code></li>
    </ul>
    <code>sizeof(value_type)</code> must equal <code>sizeof(char)</code>.
    The standard containers <code>std::vector&lt;uint8_t&gt;</code>
    and <code>std::vector&lt;std::byte&gt;</code> (since C++17) satisfy these requirements.
    </td>
  </tr>
</table>

#### Exceptions

Any exceptions thrown by `resize()`. If `resize()` throws, `dest` is unchanged.

### Examples

#### Copy an indefinite-length CBOR byte string into a std::vector<uint8_t>

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <vector>
#include <cstdint>
#include <iostream>
#include <cassert>

namespace cbor = jsoncons::cbor;

int main()
{
    std::vector<uint8_t> data = {
        0x5F,                   // Start indefinite-length byte string
        0x42, 0x01, 0x02,       // Chunk 1: 2 bytes
        0x43, 0x03, 0x04, 0x05, // Chunk 2: 3 bytes
        0xFF                    // Break
    };

    auto item_result = cbor::ondemand::read_item(data);
    assert(item_result);
    auto item = *item_result;

    // An indefinite-length byte string cannot be accessed
    // as a single contiguous borrowed view.   
    if (auto bstr_result = (item).get_byte_string(); bstr_result)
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
    if (auto bstr_result = (item).copy_byte_string(buf); bstr_result)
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

