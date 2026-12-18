### jsoncons::cbor::ondemand::cbor_item::map_view::find

```cpp
iterator find(const char* key) const;                     (1)

template <typename StringViewLike>
iterator find(StringViewLike key) const;                  (2)

template <typename UnsignedInteger>
iterator find(UnsignedInteger key) const;                 (3)

iterator find(iterator hint, const char* key) const;      (4)

template <typename StringViewLike>
iterator find(iterator hint, StringViewLike key) const;   (5)

template <typename UnsignedInteger>
iterator find(iterator hint, UnsignedInteger key) const;  (6)
```

1–3) Finds an entry with the specified key, starting from the beginning of the map.

4–6) Finds an entry with the specified key, starting at hint and wrapping 
around to the beginning of the map if necessary.  Each entry is examined 
at most once.  

When keys are looked up in encoding order, using the iterator returned by 
the previous lookup as a hint is significantly more efficient than 
repeatedly searching from the beginning of the map.  

#### Return value

An iterator to the first matching entry encountered in the search, or `end()` 
if no matching entry is found.

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage fails when 
traversing deeply nested items.

### Examples

#### Access entry by string key, search starts from the beginning of the map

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
foo: 1
bar: 2
baz: 3
```

#### Find entries by key, using the previous search result as a hint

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
