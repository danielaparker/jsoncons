// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_URI_HPP
#define JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_URI_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <system_error>

#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/uri.hpp>
#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>
#include <jsoncons_ext/jsonschema/jsonschema_error.hpp>

namespace jsoncons {
namespace jsonschema {

    class schema_uri
    {
        using char_type = char;
        using string_view_type = jsoncons::string_view;

        jsoncons::uri uri_;
        std::string identifier_;
        bool has_plain_name_fragment_{false};
    public:
        schema_uri() = default;

        explicit schema_uri(string_view_type uri)
        {
            uri_ = jsoncons::uri(uri);
            if (!uri_.encoded_fragment().empty())
            {
                identifier_ = uri_.fragment();
                std::error_code ec;
                jsonpointer::json_pointer::parse(identifier_, ec);
                has_plain_name_fragment_ = ec ? true : false;
            }
            else
            {
                has_plain_name_fragment_ = false;
            }
        }

        explicit schema_uri(const uri& uri)
            : uri_{uri}
        {
            if (!uri_.encoded_fragment().empty())
            {
                identifier_ = uri_.fragment();
                std::error_code ec;
                jsonpointer::json_pointer::parse(identifier_, ec);
                has_plain_name_fragment_ = ec ? true : false;
            }
            else
            {
                has_plain_name_fragment_ = false;
            }
        }

        const jsoncons::uri& uri() const
        {
            return uri_;
        }

        bool has_fragment() const
        {
            return !uri_.encoded_fragment().empty();
        }

        bool has_plain_name_fragment() const
        {
            return has_plain_name_fragment_;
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
            return identifier_;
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
            if (has_plain_name_fragment())
                return *this;

            jsoncons::jsonpointer::json_pointer pointer(std::string(uri_.encoded_fragment()));
            pointer /= field;

            jsoncons::uri new_uri(uri_, uri_fragment_part, pointer.to_string());

            return schema_uri(std::move(new_uri));
        }

        schema_uri append(std::size_t index) const
        {
            if (has_plain_name_fragment())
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

} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_URI_HPP
