// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_JSONSCHEMA_POLICIES_ANCHOR_POLICY_HPP
#define JSONCONS_EXT_JSONSCHEMA_POLICIES_ANCHOR_POLICY_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/utility/string_utils.hpp>

#include <jsoncons_ext/jsonschema/common/compilation_context.hpp>
#include <jsoncons_ext/jsonschema/common/schema_validator.hpp>
#include <jsoncons_ext/jsonschema/evaluation_options.hpp>

namespace jsoncons {
namespace jsonschema {

class anchor_policy
{
public:
    virtual ~anchor_policy() noexcept = default;
    virtual bool is_name_valid(jsoncons::string_view name) const = 0;
};

class anchor_policy_201909 : public anchor_policy
{
public:
    bool is_name_valid(jsoncons::string_view name) const final
    {
        if (name.empty())
        {
            return false;
        }
        const char first = name[0];
        if (!((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z')))
        {
            return false;
        }

        for (std::size_t i = 1; i < name.size(); ++i)
        {
            const char c = name[i];
                switch (c)
                {
                    case '-':
                    case '_':
                    case ':':
                    case '.':
                        break;
                    default:
                        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                        {
                            return false;
                        }
                        break;
                }
        }
        return true;
    }
};

class anchor_policy_202012 : public anchor_policy
{
public:
    bool is_name_valid(jsoncons::string_view name) const final
    {
        if (name.empty())
        {
            return false;
        }
        const char first = name[0];
        if (!((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z') || first == '_'))
        {
            return false;
        }

        for (std::size_t i = 1; i < name.size(); ++i)
        {
            const char c = name[i];
            switch (c)
            {
                case '-':
                case '_':
                case '.':
                    break;
                default:
                    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                    {
                        return false;
                    }
                    break;
            }
        }
        return true;
    }
};


} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_POLICIES_ANCHOR_POLICY_HPP
