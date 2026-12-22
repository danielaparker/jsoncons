### jsoncons::cbor::ondemand::read_options

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

class read_options;
```

Specifies options for reading CBOR data with read_item and read_sequence.  

By default, the maximum permitted nesting depth is 1024, and UTF-8 
validation is enabled.  

#### Static data members

Member                    | Value
--------------------------|-----------
default_max_nesting_depth | 1024

#### Member functions

    std::size_t max_nesting_depth() const noexcept;
Returns the maximum permitted nesting depth.

    read_options& max_nesting_depth(std::size_t value) noexcept;
Sets the maximum permitted nesting depth and returns `*this`.

    bool validate_utf8() const noexcept;
Checks whether UTF-8 validation is enabled when reading CBOR data.

    read_options& validate_utf8(bool value) noexcept;
Enables or disables UTF-8 validation when reading CBOR data and returns *this.

If UTF-8 validation is disabled, text strings containing invalid UTF-8 are accepted. The text string access functions do not perform UTF-8 validation, allowing the caller to examine the contents of such strings.

### Examples

#### Read a text string containing invalid UTF-8 with and without UTF-8 validation

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/byte_string.hpp>
#include <vector>
#include <iostream>

namespace cbor = jsoncons::cbor;

int main()
{
    const std::vector<uint8_t> data = {
        0x63,             // CBOR text string, length 3
        0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
    };

    // (1) UTF-8 validation enabled (default)
    auto result1 = cbor::ondemand::read_item(data);
    if (!result1)
    {
        std::cout << "(1) " << result1.error().message() << "\n";
    }

    // (2) UTF-8 validation disabled
    auto result2 = cbor::ondemand::read_item(data,
        cbor::ondemand::read_options{}.validate_utf8(false));
    if (!result2)
    {
        std::cout << "(2) " << result2.error().message() << "\n";
        return 1;
    }

    auto item = *result2;
    auto str_result = item.get_string();
    if (!str_result)
    {
        std::cout << "(2) " << str_result.error().message() << "\n";
        return 1;
    }    
    std::cout << "(2) " << jsoncons::byte_string_view(*str_result) << "\n";
}
```
Output:

```
(1) Illegal UTF-8 encoding in text string at position 1
(2) 61 ff 62
```



