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
    <td><code><a href=at.md>at</code></a></td>
    <td>Access specified entry.</td> 
  </tr>
  <tr>
    <td><code><a href=find.md>find</a></code></td>
    <td>Finds entry with specific key.</td> 
  </tr>
</table>

