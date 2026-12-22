### jsoncons::cbor::ondemand::cbor_item::as_map

```cpp
map_view as_map() const noexcept;
```
Returns a map view of a cbor item.

#### Return value

The return value is a value of type [map_view](./map_view.md).

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage is required due to deep nesting and fails.

