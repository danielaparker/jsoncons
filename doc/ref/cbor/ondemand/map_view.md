### jsoncons::cbor::ondemand::cbor_item

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

An `cbor_item` is one complete, structurally valid encoding. 

#### Helper types

class cbor_item::map_view
{
public:
    map_iterator begin() const;
    map_iterator end() const noexcept;
    bool empty() const noexcept;
    access_result<cbor_item> at(const char* key) const noexcept;
    template <typename StringViewLike>
    access_result<cbor_item> at(StringViewLike key) const noexcept;
    template <typename UnsignedInteger>
    access_result<cbor_item> at(UnsignedInteger key) const noexcept;
    cbor_item::map_view::iterator find(const char* key) const noexcept;
    template <typename StringViewLike>
    cbor_item::map_view::iterator find(StringViewLike key) const noexcept;
    template <typename UnsignedInteger>
    cbor_item::map_view::iterator find find(UnsignedInteger key) const noexcept;
};

Member type                         |Definition
------------------------------------|------------------------------
`value_type`                        | std::pair<cbor_item,cbor_item>
`reference_type`                    | value_type
`iterator`|A [LegacyInputIterator](https://en.cppreference.com/cpp/named_req/InputIterator) to `value_type`
`const_iterator`|`iterator`

#### Accessors

<table border="0">
  <tr>
    <td><code>cbor_major_type major_type() const noexcept</code></td>
    <td>Returns a <a href="../cbor_major_type.md">cbor_major_type</></td> 
  </tr>
</table>

### Examples

