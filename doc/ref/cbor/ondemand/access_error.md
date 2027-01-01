### jsoncons::cbor::ondemand::access_error

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class access_errc;

class access_error;
```

### enum class access_errc

#### Member constants

Name                    | Definition 
------------------------|---------------
`invalid_cbor`          | CBOR syntax, structure, or tag semantics are violated.
`result_out_of_range`   | A numeric item is out of range 
`type_mismatch`         | The CBOR value's type is incompatible with the requested type.
`non_contiguous`        | A zero-copy view cannot be returned
`key_not_found`         | Key not found
`invalid_utf8`          | The text string contains invalid UTF-8

### class access_error

#### Accessors

    access_errc code() const noexcept;
Returns an error code.

    const uint8_t* ptr() const noexcept;
Returns a pointer of type `const uint8_t*`.

    std::string message() const;
Returns an error message


