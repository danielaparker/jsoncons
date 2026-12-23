### jsoncons::cbor::ondemand::cbor_item::map_view::at

```cpp
access_result<cbor_item> at(const char* key) const;      (1)

template <typename StringViewLike>
access_result<cbor_item> at(StringViewLike key) const;   (2)

template <typename UnsignedInteger>
access_result<cbor_item> at(UnsignedInteger key) const;  (3)
```

1–3) Finds an entry with the specified key, starting from the beginning of the map.

#### Return value

On success, the first matching entry encountered in the search.

On failure, the return value holds an unexpected value of type [access_error](access_error.md).

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage fails when 
traversing deeply nested items.

#### See also

- [find](find.md)

### Examples

#### Access a definite-length text string

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{

#### Retrieve entries by string key, starting from the beginning of the map

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>
#include <string>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0xA3,                         // Map with 3 key-value pairs
        0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
        0x01,                         // Value: 1
        0x63, 0x62, 0x61, 0x72,       // Key: "bar"
        0x02,                         // Value: 2
        0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
        0x03                          // Value: 3
    };

    auto item_result = cbor::ondemand::read_item(data);   
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();   

    std::cout << "(1) ";
    if (auto result = map_view.at("bar"); result)
    {
        auto notation_result = diagnostic_notation(*result);
        if (!notation_result)
        {
            std::cout << notation_result.error().message() << "\n";
            return 1;
        }
        std::cout << *notation_result << "\n";
    }
    else
    {
        std::cout << result.error().message() << "\n";
    }

    std::cout << "(2) ";
    if (auto result = map_view.at("qux"); result)
    {
        auto notation_result = diagnostic_notation(*result);
        if (!notation_result)
        {
            std::cout << notation_result.error().message() << "\n";
            return 1;
        }
        std::cout << *notation_result << "\n";
    }
    else
    {
        std::cout << result.error().message() << "\n";
    }
}
```
Output:
```
(1) 2
(2) Key not found
```

#### Retrieve entries by unsigned key, starting from the beginning of the map

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>
#include <string>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0xA3,       // Map with 3 key-value pairs
        0x01,       // Key: unsigned integer 1
        0x0A,       // Value: 10
        0x02,       // Key: unsigned integer 2
        0x14,       // Value: 20
        0x03,       // Key: unsigned integer 3
        0x18, 0x1E  // Value: 30
    };

    auto item_result = cbor::ondemand::read_item(data);   
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;
    auto map_view = item.as_map();

    if (auto result = map_view.at(1u); result)
    {
        auto notation_result = diagnostic_notation(*result);
        if (!notation_result)
        {
            std::cout << notation_result.error().message() << "\n";
            return 1;
        }
        std::cout << *notation_result << "\n";
    }
    else
    {
        std::cout << "(1) " << result.error().message() << "\n";
    }

    if (auto result = map_view.at(4u); result)
    {
        auto notation_result = diagnostic_notation(*result);
        if (!notation_result)
        {
            std::cout << notation_result.error().message() << "\n";
            return 1;
        }
        std::cout << *notation_result << "\n";
    }
    else
    {
        std::cout << "(2) " << result.error().message() << "\n";
    }
}
```
Output:
```
(1) 10
(2) Key not found
```

