### jsoncons::cbor::ondemand::cbor_item::child_view

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
```

An `cbor_item` is one complete, structurally valid encoding. 

#### Member types

Member type                         |Definition
------------------------------------|------------------------------
`value_type`                        | `cbor_item`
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
</table>

### Examples

