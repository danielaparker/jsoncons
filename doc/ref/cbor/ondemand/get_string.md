### jsoncons::cbor::ondemand::cbor_item::get_string, jsoncons::cbor::ondemand::cbor_item::get_u8string

```cpp
access_result<jsoncons::string_view> get_string() const noexcept;      (1)

access_result<jsoncons::u8string_view> get_u8string() const noexcept;  (2)
```

(1) Returns a borrowed view of a definite-length CBOR text string as a `jsoncons::string_view`.

(2) Returns a borrowed view of a definite-length CBOR text string as a `jsoncons::u8string_view`. 
This function is available only if `__cpp_char8_t` is defined.

Neither function performs UTF-8 validation.  If UTF-8 validation was 
disabled when reading the CBOR data, the returned view may contain invalid 
UTF-8.  

Indefinite-length text strings are not supported by either function.  Use 
[copy_string](copy_string.md) instead.  

#### Return value

(1) On success, an `access_result<jsoncons::string_view>` holding a borrowed view of the text string.

(2) On success, an `access_result<jsoncons::string_view>` holding a borrowed view of the text string.

On failure, the return value holds an unexpected value of type [access_error](access_error.md).

### Examples

#### Retrieve a definite-length text string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
        0x78, 0x3C,                         // Text string, 60 bytes
        0x57, 0x69, 0x74, 0x68, 0x6F, 0x75,
        0x74, 0x20,                         
        0x6D, 0x75, 0x73, 0x69, 0x63, 0x2C,
        0x20,                               
        0x6C, 0x69, 0x66, 0x65, 0x20,       
        0x77, 0x6F, 0x75, 0x6C, 0x64, 0x20, 
        0x62, 0x65, 0x20,                   
        0x61, 0x20,                         
        0x6D, 0x69, 0x73, 0x74, 0x61, 0x6B,
        0x65,                               
        0x20, 0x2D, 0x20,                   
        0x46, 0x72, 0x69, 0x65, 0x64, 0x72,
        0x69, 0x63, 0x68, 0x20,             
        0x4E, 0x69, 0x65, 0x74, 0x7A, 0x73,
        0x63, 0x68, 0x65                    
    };

    auto item_result = cbor::ondemand::read_item(data);
    assert(item_result);

    auto item = *item_result;
    if (auto str_result = item.get_string(); str_result)
    {
        std::cout << *str_result << "\n";
    }
    else
    {
        std::cout << str_result.error().message() << "\n";
    }
}
```
Output:

```
Without music, life would be a mistake - Friedrich Nietzsche
```

#### Try reading a definite-length text string containing invalid UTF-8

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
        0x63,             // CBOR text string, length 3
        0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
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
Illegal UTF-8 encoding in text string at position 1
```

#### Retrieve a tagged date/time string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <vector>
#include <iostream>

int main()
{
    // 55799(0("2026-12-22T12:00:00Z"))
    const std::vector<uint8_t> data = {
        0xD9, 0xD9, 0xF7, // Tag 55799 (self-described CBOR)
        0xC0,             // Tag 0 (date/time string)
        0x74,             // Text string, length 20
        '2', '0', '2', '6', '-', '1', '2', '-', '2', '2',
        'T', '1', '2', ':', '0', '0', ':', '0', '0', 'Z'
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }

    auto item = *item_result;

    if (item.reverse_tags().front() == cbor::cbor_tag::date_time_string)
    {
        auto str_result = item.get_string();
        if (!str_result)
        {
            std::cout << str_result.error().message() << "\n";
            return 1;
        }

        std::cout << "Date/time string: " << *str_result << "\n";
    }
}
```
Output:

```
Date/time string: 2026-12-22T12:00:00Z
```

