### jsoncons::cbor::ondemand::validation_error

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class validation_errc_errc;

class validation_error;
```

### enum class validation_errc_errc

#### Member constants

Name                    | Definition 
------------------------|---------------
`type_mismatch`         | The item is not a CBOR text string.
`invalid_utf8`          | The text string contains invalid UTF-8

### class validation_error

#### Accessors

    validation_errc_errc code() const noexcept;
Returns an error code.

    const uint8_t* ptr() const noexcept;
Returns a pointer of type `const uint8_t*`.

    std::string message() const;
Returns an error message


