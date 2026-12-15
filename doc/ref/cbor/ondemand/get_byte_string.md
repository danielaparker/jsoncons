### jsoncons::cbor::ondemand::cbor_item::get_byte_string

```cpp
access_result<jsoncons::span<const uint8_t>> get_byte_string() const noexcept;
```

Returns a borrowed view of a definite-length CBOR byte string as a `jsoncons::span<const uint8_t>`.
Indefinite-length byte strings are not supported by this function. Use [copy_byte_string](copy_byte_string.md) instead.

#### Return value

On success, an `access_result<jsoncons::span<const uint8_t>>` holding a borrowed view of the byte string.

On failure, the return value holds an unexpected value of type [access_error](access_error.md).

### Examples

#### Access a definite-length byte string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
        0x45,                         // Byte string, length 5
        0x01, 0x02, 0x03, 0x04, 0x05  // Byte string contents
    };

    auto item_result = cbor::ondemand::read_item(data);
    assert(item_result);

    auto item = *item_result;
    if (auto bstr_result = item.get_byte_string(); bstr_result)
    {
        std::cout << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << bstr_result.error().message() << "\n";
    }
}
```
Output:

```
01 02 03 04 05
```

#### Try accessing an indefinite-length byte string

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
    assert(item_result);

    auto item = *item_result;

    // An indefinite-length byte string cannot be accessed
    // as a single contiguous borrowed view.   
    if (auto bstr_result = item.get_byte_string(); bstr_result)
    {
        std::cout << jsoncons::byte_string_view(*bstr_result) << "\n";
    }
    else
    {
        std::cout << bstr_result.error().message() << "\n";
    }
}
```
Output:

```
A zero-copy view cannot be returned
```

Use [copy_byte_string](copy_byte_string.md) instead, which concatenates the chunks. 
