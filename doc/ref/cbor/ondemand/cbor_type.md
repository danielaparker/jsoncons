### jsoncons::cbor::ondemand::cbor_type

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class cbor_type : uint8_t
{
    integer          = 0,
    byte_string      = 0x40,
    text_string      = 0x60,
    array            = 0x80,
    map              = 0xa0,
    boolean          = 0xf5,
    null             = 0xf6,
    undefined        = 0xf7,
    float16          = 0xf9,
    float32          = 0xfa,
    float64          = 0xfb,
    bignum           = 0xfc,
    bigdecimal       = 0xfd,
    bigfloat         = 0xfe,
    simple           = 0xe0,
};                   
``

The enum `cbor_type` groups and splits CBOR major types using additional information and the innermost tag 
to present a logical type mapping. You can still access the raw CBOR type information for an
item through the `major_type()`, `additional_info()` and `tags()` functions.  

### Mapping rules

<table>
  <thead>
    <tr>
      <th scope="col">CBOR Major Type</th>
      <th scope="col">cbor_type</th>
      <th scope="col">Mapping rule</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>0: Unsigned Integer<br>1: Negative Integer</td>
      <td>integer</td>
      <td>Both Major Types 0 and 1 map to **integer**</td>
    </tr>
    <tr>
      <td>2: Byte String</td>
      <td>byte_string<br>bignum</td>
      <td>Major Type 2 is split into distinct cbor_type constants based on the innermost tag</td>
    </tr>
    <tr>
      <td>3: Text String</td>
      <td>text_string</td>
      <td>Direct match</td>
    </tr>
    <tr>
      <td>4: Array</td>
      <td>array<br>bigdecimal<br>bigfloat</td>
      <td>Major Type 4 is split into distinct cbor_type constants based on the innermost tag</td>
    </tr>
    <tr>
      <td>5: Map</td>
      <td>map</td>
      <td>Direct match</td>
    </tr>
    <tr>
      <td>6: Tag</td>
      <td>n/a</td>
      <td>Excluded</td>
    </tr>
    <tr>
      <td>7: Simple</td>
      <td>simple<br>boolean<br>null<br>undefined<br>float16<br>float32<br>float64</td>
      <td>Major Type 7 is split into distinct cbor_type constants based on the 5-bit Additional Information field.</td>
    </tr>
  </tbody>
</table>

