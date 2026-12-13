### jsoncons::cbor::ondemand::cbor_item::find

```cpp
iterator find(const char* key) const noexcept;                    (1)

template <typename StringViewLike>
iterator find(StringViewLike key) const noexcept;                 (2)

template <typename UnsignedInteger>
iterator find(UnsignedInteger key) const noexcept;                (3)

iterator find(iterator hint, const char* key) const noexcept;     (4)

template <typename StringViewLike>
iterator find(iterator hint, StringViewLike key) const noexcept;  (5)

template <typename UnsignedInteger>
iterator find(iterator hint, UnsignedInteger key) const noexcept; (6)
```

1–3) Finds an item with the specified key, starting from the beginning.

4–6) Finds an item with the specified key, starting at hint and 
wrapping around to the beginning if necessary. Each item is examined at most once.

#### Return value

### Examples

#### Find item with specific key, each time starting from beginning

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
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
    auto map_view = (*item_result).as_map();
    auto it = map_view.find("foo");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find("bar");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find("baz");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";

    return 0;
}
```
Output:
```
foo: 1
bar: 2
baz: 3
```

#### Find item with specific key, each time starting from last position

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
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
    auto map_view = (*item_result).as_map();
    auto it = map_view.find("foo");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find(it, "bar");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";
    it = map_view.find(it, "baz");
    assert(it != map_view.end());
    std::cout << (*it).first.get_string().value_or("") << ": " << (*it).second.get_int64().value_or(0) << "\n";

    return 0;
}
```
Output:
```
foo: 1
bar: 2
baz: 3
```
