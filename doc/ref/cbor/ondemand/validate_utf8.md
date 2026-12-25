### jsoncons::cbor::ondemand::validate_utf8

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

expected<void, validation_error> validate_utf8(const cbor_item& item) noexcept;
```

Validates the UTF-8 encoding of a definite-length or indefinite-length 
CBOR text string. For an indefinite-length text string, each chunk is 
validated independently.

#### Return value

A successful result if the text string contains valid UTF-8, or an unexpected 
[validation_error](validation_error.md) otherwise.

### Examples

####

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0x83,                               // Array, 3 elements

        0x65,                               // Text string, 5 bytes
        0x48, 0x65, 0x6C, 0x6C, 0x6F,       // "Hello"

        0x63,                               // Text string, 3 bytes
        0x61, 0xFF, 0x62,                   // Invalid UTF-8

        0x7F,                               // Indefinite-length text string
            0x65,                           // Text string, 5 bytes
            0x48, 0x65, 0x6C, 0x6C, 0x6F,   // "Hello"
            0x63,                           // Text string, 3 bytes
            0x61, 0xFF, 0x62,               // Invalid UTF-8
        0xFF                                // Break
    };

    auto result = cbor::ondemand::read_item(data,
        cbor::ondemand::read_options{}.validate_utf8(false));

    if (!result)
    {
        std::cerr << result.error().message() << "\n";
        return 1;
    }

    for (auto child : (*result).children())
    {
        auto validation_result = cbor::ondemand::validate_utf8(child);

        if (validation_result)
        {
            std::cout << "Valid UTF-8\n";
        }
        else
        {
            std::cout << validation_result.error().message() << "\n";
        }
    }
}
```

Output:

```
Valid UTF-8
The text string contains invalid UTF-8
The text string contains invalid UTF-8
```
