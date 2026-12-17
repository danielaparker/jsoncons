// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_REGISTRY_HPP
#define JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_REGISTRY_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/utility/string_utils.hpp>

#include <jsoncons_ext/jsonschema/common/compilation_context.hpp>
#include <jsoncons_ext/jsonschema/common/compiled_schema.hpp>
#include <jsoncons_ext/jsonschema/common/schema_readers.hpp>
#include <jsoncons_ext/jsonschema/common/schema_location.hpp>
#include <jsoncons_ext/jsonschema/evaluation_options.hpp>

namespace jsoncons {
namespace jsonschema {

template <typename Json>
class schema_registry
{
public:
    using schema_store_type = std::map<jsoncons::uri, compiled_schema<Json>*>;
    using schema_ptr_type = typename std::unique_ptr<compiled_schema<Json>>;
    using schema_location_type = schema_location<Json>;
private:
    std::unique_ptr<Json> root_schema_ptr_;
    schema_store_type schema_store_; 
    std::vector<schema_ptr_type> subschemas_;
    std::vector<schema_location_type> unresolved_refs_;
    std::map<jsoncons::uri, Json> unknown_keywords_;  // reg 

public:

    schema_registry(std::unique_ptr<Json>&& root_schema_ptr)
        : root_schema_ptr_(std::move(root_schema_ptr))
    {
    }

    const Json& root_schema() const
    {
        return *root_schema_ptr_;
    }

    const std::vector<schema_location_type>& unresolved() const
    {
        return unresolved_refs_;
    }

    std::vector<schema_location_type>& unresolved() 
    {
        return unresolved_refs_ ;
    }

    const std::map<jsoncons::uri, Json>& unknown_keywords() const
    {
        return unknown_keywords_;
    }

    std::map<jsoncons::uri, Json>& unknown_keywords() 
    {
        return unknown_keywords_ ;
    }

    const schema_store_type& store() const
    {
        return schema_store_;
    }

    void add_unknown_keyword(const jsoncons::uri& uri, const Json& value)
    {
        this->unknown_keywords_.emplace(uri, value);
    }

    void save_schema(schema_ptr_type&& schema)
    {
        subschemas_.emplace_back(std::move(schema));
    }

    void add_unresolved_ref(schema_location_type&& ref)
    {
        this->unresolved_refs_.push_back(std::move(ref));
    }
    
    std::unique_ptr<document_schema<Json>> get_document_schema(schema_ptr_type&& root)
    {                        
        resolve_references();
        return jsoncons::make_unique<document_schema<Json>>(std::move(root_schema_ptr_), std::move(subschemas_), std::move(root));
    }

    void resolve_references()
    {
        for (auto& ref : unresolved_refs_)
        {
            auto it = schema_store_.find(ref.base_uri);
            if (it == schema_store_.end())
            {
                JSONCONS_THROW(schema_error("Undefined reference " + ref.base_uri.string()));
            }
            if ((*it).second == nullptr)
            {
                JSONCONS_THROW(schema_error("Null referred schema " + ref.base_uri.string()));
            }
            ref.schema->set_referred_schema((*it).second);
        }
    }

    void insert_schema(const schema_uri& target, compiled_schema<Json>* s)
    {
        this->schema_store_.emplace(target.uri(), s);
    }

    bool has_unresolved_ref(const schema_uri& new_uri) const
    {
        auto it = std::find_if(this->unresolved_refs_.begin(), this->unresolved_refs_.end(),
                [new_uri](const schema_location<Json>& pr) {return pr.base_uri == new_uri.uri();});

        return it != this->unresolved_refs_.end();
    }
};

} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_REGISTRY_HPP
