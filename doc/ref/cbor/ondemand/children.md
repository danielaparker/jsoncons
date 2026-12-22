### jsoncons::cbor::ondemand::cbor_item::children

```cpp
child_view children() const noexcept;
```
Returns the data items an item is made of, as checked items: an
array's elements, a map's keys and values alternating, or the definite-length
chunks of an indefinite-length string (RFC 8949 section 3.2.3). It is empty
for anything else. Each child is measured once as the iteration reaches it;
the last child of a definite-length container is not measured at all, since
it ends where its parent does.

#### Return value

The return value is a value of type [child_view](./child_view.md).

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage is required due to deep nesting and fails.

### Examples

#### Indefinite length string chunks

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
0x7f,                // Start indefinite-length text string (major type 3)
0x62, 'h', 'e',      // Text string chunk of length 2: "he"
0x63, 'l', 'l', 'o', // Text string chunk of length 3: "llo"
0xff                 // Break: end indefinite-length text string
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        return 1;
    }

    for (cbor::ondemand::cbor_item chunk : (*item_result).children())
    {
        assert(chunk.type() == cbor::ondemand::cbor_type::text_string);
        assert(!chunk.indefinite());
        auto sv_result = chunk.get_string();
        std::cout << *sv_result << "\n";
    }

    return 0;
}
```
Output:
```
he
llo
```

#### Array children

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
0x83,                // Array of 3 elements (major type 4)
0x01,                // Unsigned integer: 1
0x82,                // Nested array of 2 elements (major type 4)
    0x02,            // Unsigned integer: 2
    0x03,            // Unsigned integer: 3
0x63, 'a', 'b', 'c'  // Text string of length 3: "abc"
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<cbor::ondemand::cbor_item> children;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        children.push_back(child);
    }
    assert(children.size() == 3);
    assert(children[0].major_type() == cbor::cbor_major_type::unsigned_integer);
    assert(children[0].type() == cbor::ondemand::cbor_type::unsigned_integer);
    assert(children[0].argument() == 1);
    assert(children[1].type() == cbor::ondemand::cbor_type::array);
    assert(children[1].encoded_bytes().data() == data.data() + 2);
    assert(children[1].encoded_bytes().size() == 3);
    assert(children[2].type() == cbor::ondemand::cbor_type::text_string);
    cbor::ondemand::access_result<jsoncons::string_view> r1;
    assert((r1 = children[2].get_string()));
    assert(*r1 == "abc");

    std::vector<uint64_t> nested;
    for (cbor::ondemand::cbor_item grandchild : children[1].children())
    {
        cbor::ondemand::access_result<uint64_t> r;
        assert((r = grandchild.get_uint64()));
        nested.push_back(*r);
    }
    assert(nested.size() == 2);
    assert(nested[0] == 2);
    assert(nested[1] == 3);
}

#### Definite length map children

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
0xa2,       // Map of 2 key-value pairs (major type 5)
0x01, 0x02, // Key: 1, Value: 2
0x03, 0x04  // Key: 3, Value: 4
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<uint64_t> values;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        auto result = child.get_uint64();
        assert(result);
        std::cout << *result << "\n";
    }
}
```
Output:
```
1
2
3
4
```

#### Indefinite length map children

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    std::vector<uint8_t> data = {
0xbf,       // Start indefinite-length map (major type 5)
0x01, 0x02, // Key: 1, Value: 2
0x03, 0x04, // Key: 3, Value: 4
0xff        // Break: end indefinite-length map
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    std::vector<uint64_t> values;
    for (cbor::ondemand::cbor_item child : item.children())
    {
        auto result = child.get_uint64();
        assert(result);
        std::cout << *result << "\n";
    }
}
```
Output:
```
1
2
3
4
```

