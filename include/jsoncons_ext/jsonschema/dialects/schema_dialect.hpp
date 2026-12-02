// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_JSONSCHEMA_DIALECTS_SCHEMA_DIALECT_HPP
#define JSONCONS_EXT_JSONSCHEMA_DIALECTS_SCHEMA_DIALECT_HPP

#include <jsoncons_ext/jsonschema/policies/anchor_policy.hpp>

namespace jsoncons {
namespace jsonschema {

class schema_dialect
{
public:
    virtual const anchor_policy& anchors() const = 0;
};

} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_DIALECTS_SCHEMA_DIALECT_HPP
