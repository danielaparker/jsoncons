// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_LOCATION_HPP
#define JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_LOCATION_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <map>
#include <system_error>

#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/uri.hpp>
#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>
#include <jsoncons_ext/jsonschema/jsonschema_error.hpp>

namespace jsoncons {
namespace jsonschema {

template <typename Json>
class compiled_schema;

template <typename Json>
class schema_ref
{
public:
    virtual ~schema_ref() = default;
    virtual void set_referred_schema(const compiled_schema<Json>* target) = 0;
};

class schema_uri
{
    using char_type = char;
    using string_view_type = jsoncons::string_view;

    jsoncons::uri uri_;
    std::string fragment_;
    bool has_plain_name_{false};
    bool has_pointer_{false};
public:
    schema_uri() = default;

    explicit schema_uri(string_view_type uri)
    {
        uri_ = jsoncons::uri(uri);
        if (uri_.has_fragment())
        {
            fragment_ = uri_.fragment();
            std::error_code ec;
            jsonpointer::json_pointer::parse(fragment_, ec);
            if (ec)
            {
                has_plain_name_ = true;
            }
            else
            {
                has_pointer_ = true;
            }
        }
    }

    explicit schema_uri(const uri& uri)
        : uri_{uri}
    {
        if (!uri_.encoded_fragment().empty())
        {
            fragment_ = uri_.fragment();
            std::error_code ec;
            jsonpointer::json_pointer::parse(fragment_, ec);
            has_plain_name_ = ec ? true : false;
        }
        else
        {
            has_plain_name_ = false;
        }
    }

    const jsoncons::uri& uri() const
    {
        return uri_;
    }

    bool has_fragment() const
    {
        return uri_.has_fragment();
    }

    bool has_plain_name() const noexcept
    {
        return has_plain_name_;
    }

    bool has_pointer() const noexcept
    {
        return has_pointer_;
    }

    jsoncons::uri base() const
    {
        return uri_.base();
    }

    std::string path() const
    {
        return uri_.path();
    }

    bool is_absolute() const
    {
        return uri_.is_absolute();
    }

    std::string fragment() const
    {
        return fragment_;
    }

    int compare(const schema_uri& other) const
    {
        int result = uri_.compare(other.uri_);
        if (result != 0) 
        {
            return result;
        }
        return result; 
    }

    schema_uri append(const char_type* field) const
    {
        return append(jsoncons::string_view{field});
    }

    template <typename StringViewLike>
    typename std::enable_if<ext_traits::is_string_view_of<StringViewLike,char_type>::value,schema_uri>::type
    append(const StringViewLike& field) const
    {
        if (has_plain_name())
            return *this;

        jsoncons::jsonpointer::json_pointer pointer(std::string(uri_.encoded_fragment()));
        pointer /= field;

        jsoncons::uri new_uri(uri_, uri_fragment_part, pointer.to_string());

        return schema_uri(std::move(new_uri));
    }

    schema_uri append(std::size_t index) const
    {
        if (has_plain_name())
            return *this;

        jsoncons::jsonpointer::json_pointer pointer(std::string(uri_.encoded_fragment()));
        pointer /= index;

        jsoncons::uri new_uri(uri_, uri_fragment_part, pointer.to_string());

        return schema_uri(std::move(new_uri));
    }

    std::string string() const
    {
        std::string s = uri_.string();
        return s;
    }

    friend bool operator==(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) == 0;
    }

    friend bool operator!=(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) != 0;
    }

    friend bool operator<(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) < 0;
    }

    friend bool operator<=(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) <= 0;
    }

    friend bool operator>(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) > 0;
    }

    friend bool operator>=(const schema_uri& lhs, const schema_uri& rhs)
    {
        return lhs.compare(rhs) >= 0;
    }
private:
};

template <typename Json>
struct schema_location
{
    schema_ref<Json>* schema;
    jsoncons::uri base_uri;
};

} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_LOCATION_HPP
