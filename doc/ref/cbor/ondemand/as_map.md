### jsoncons::cbor::ondemand::cbor_item::as_map

```cpp
map_view as_map() const noexcept;
```
Returns a map view of a cbor item.

#### Return value

The return value is a value of type [map_view](./map_view.md).

#### Exceptions

May throw std::bad_alloc if allocation of internal stack storage is required due to deep nesting and fails.

### Examples

#### Access mapped value with string key

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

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
    if (auto key_result = map_view.at("bar"); key_result)
    {
        if (auto val_result = (*key_result).get_uint64(); val_result)
        {
            std::cout << "(1) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(1) " << key_result.error().message() << "\n";
    }
    if (auto key_result = map_view.at("qux"); key_result)
    {
        if (auto val_result = (*key_result).get_uint64(); val_result)
        {
            std::cout << "(2) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(2) " << key_result.error().message() << "\n";
    }
}
```
Output:
```
(1) 2
(2) Key not found
```

#### Access mapped value with unsigned integer key

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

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
    if (auto key_result = map_view.at(1u); key_result)
    {
        if (auto val_result = (*key_result).get_uint64(); val_result)
        {
            std::cout << "(1) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(1) " << key_result.error().message() << "\n";
    }
    if (auto key_result = map_view.at(4u); key_result)
    {
        if (auto val_result = (*key_result).get_uint64(); val_result)
        {
            std::cout << "(2) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(2) " << key_result.error().message() << "\n";
    }
}
```
Output:
```
(1) 10
(2) Key not found
```

#### Find by string key using hint

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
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
        return 1;
    }
    auto item = *item_result;

    auto map_view = item.as_map();
    auto it = map_view.find("foo");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find(it, "bar");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find(it, "baz");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
}
```
Output:
```
foo: 1
bar: 2
baz: 3
```

