### jsoncons::cbor::ondemand::cbor_item::map_view

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

A `map_view` provides a view of a `cbor_item` as a map. 

Member type                         |Definition
------------------------------------|------------------------------
`value_type`                        | `std::pair<cbor_item,cbor_item>`
`reference_type`                    | `value_type`
`iterator`|A [LegacyInputIterator](https://en.cppreference.com/cpp/named_req/InputIterator) to `value_type`
`const_iterator`|`iterator`

#### Accessors

<table border="0">
  <tr>
    <td><code>iterator begin() const noexcept</code></td>
    <td>Returns an iterator to the beginning.</td> 
  </tr>
  <tr>
    <td><code>iterator end() const noexcept</code></td>
    <td>Returns an iterator to the end.</td> 
  </tr>
  <tr>
    <td><code>bool empty() const noexcept</code></td>
    <td>Checks whether the map is empty.</td> 
  </tr>
  <tr>
    <td><code>access_result<cbor_item> at(const char* key) const noexcept</code></td>
    <td>Access a cbor_item by string key.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename StringViewLike&lt;<br>access_result<cbor_item> at(StringViewLike key) const noexcept</code></td>
    <td>Access a cbor_item by string key.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename UnsignedInteger><br>access_result<cbor_item> at(UnsignedInteger key) const noexcept</code></td>
    <td>Access a cbor_item by unsigned integer key.</td> 
  </tr>
  <tr>
    <td><code>iterator find(const char* key) const noexcept</code></td>
    <td>Access a <code>cbor_item</code> by string key starting from the beginning.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename StringViewLike&lt;<br>iterator find(StringViewLike key) const noexcept</code></td>
    <td>Access a <code>cbor_item</code> by string key starting from the beginning.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename UnsignedInteger><br>iterator find(UnsignedInteger key) const noexcept</code></td>
    <td>Access a <code>cbor_item</code> by unsigned integer key starting from the beginning.</td> 
  </tr>
  <tr>
    <td><code>iterator find(iterator  hint, const char* key) const noexcept</code></td>
    <td>Access a cbor_item by string key starting from `hint` position, checking earlier fields if not found.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename StringViewLike&lt;<br>iterator find(iterator hint, StringViewLike key) const noexcept</code></td>
    <td>Access a cbor_item by string key starting from `hint` position, checking earlier fields if not found.</td> 
  </tr>
  <tr>
    <td><code>template &lt;typename UnsignedInteger><br>iterator find(iterator hint, UnsignedInteger key) const noexcept</code></td>
    <td>Access a cbor_item by unsigned integer key starting from `hint` position, checking earlier fields if not found.</td> 
  </tr>
</table>

### Examples

