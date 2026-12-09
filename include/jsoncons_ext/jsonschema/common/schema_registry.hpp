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
#include <jsoncons_ext/jsonschema/common/schema_location.hpp>

namespace jsoncons {
namespace jsonschema {

template <typename Json>
using resolve_uri_type = std::function<Json(const jsoncons::uri & /*id*/)>;

template <typename Json>
class schema_registry
{
public:
    using schema_store_type = std::map<jsoncons::uri, compiled_schema<Json>*>;
    using schema_location_type = schema_location<Json>;
    using schema_ptr_type = typename std::unique_ptr<compiled_schema<Json>>;
    using document_schema_type = document_schema<Json>;
    using anchor_uri_map_type = std::unordered_map<std::string,schema_uri>;
private:
    std::unique_ptr<Json> root_schema_{};
    schema_store_type* schema_store_ptr_;
    std::vector<resolve_uri_type<Json>> resolve_funcs_;
    schema_ptr_type root_;       
    std::vector<schema_ptr_type> subschemas_;
    std::vector<schema_location_type> unresolved_refs_; 
    std::map<jsoncons::uri, Json> unknown_keywords_;
public:
    schema_registry(std::unique_ptr<Json>&& /*root_schema*/, 
        schema_store_type* schema_store_ptr,
        const std::vector<resolve_uri_type<Json>>& resolve_funcs) noexcept
        : root_schema_{}, 
          schema_store_ptr_(schema_store_ptr),
          resolve_funcs_(resolve_funcs)         
    {
    }

    void insert_schema(const schema_uri& target, compiled_schema<Json>* s)
    {
        this->schema_store_ptr_->emplace(target.uri(), s);
    }

    bool has_unresolved_ref(const schema_uri& new_uri) const
    {
        auto it = std::find_if(this->unresolved_refs_.begin(), this->unresolved_refs_.end(),
                [new_uri](const schema_location<Json>& pr) {return pr.base_uri == new_uri.uri();});

        return it != this->unresolved_refs_.end();
    }

    void add_unresolved_ref(schema_location_type&& ref)
    {
        this->unresolved_refs_.push_back(std::move(ref));
    }

    void add_unknown_keyword(const jsoncons::uri& uri, const Json& value)
    {
        this->unknown_keywords_.emplace(uri, value);
    }

    std::unique_ptr<document_schema_type> get_document_schema()
    {                        
        //std::cout << "schema_store:\n";
        //for (auto& member : *schema_store_ptr_)
        //{
        //    std::cout << "    " << member.first.string() << "\n";
        //}

        // load all external schemas that have not already been loaded           
        // new unresolved refs may be added to the end as earlier ones are resolved
        for (std::size_t i = 0; i < unresolved_refs_.size(); ++i)
        {
            auto loc = unresolved_refs_[i].base_uri;
            //std::cout << "unresolved: " << loc.string() << "\n";
            if (schema_store_ptr_->find(loc) == schema_store_ptr_->end()) // registry for this file is empty
            {
                bool found = false;
                for (auto it = resolve_funcs_.begin(); it != resolve_funcs_.end() && !found; ++it)
                {
                    Json external_sch = (*it)(loc);

                    if (external_sch.is_object() || external_sch.is_bool())
                    {
                        anchor_uri_map_type anchor_dict2;
                        this->save_schema(make_cross_draft_schema(compilation_context<Json>(schema_uri(loc.base())), 
                            external_sch, {}, anchor_dict2));
                        found = true;
                    }
                }
                if (found)
                {
                    // Try resolving again
                    if (schema_store_ptr_->find(loc) == schema_store_ptr_->end()) 
                    {
                        JSONCONS_THROW(jsonschema::schema_error("Unresolved reference '" + loc.string() + "'"));
                    }
                }
                else
                {
                    JSONCONS_THROW(jsonschema::schema_error("Don't know how to load JSON Schema '" + loc.string() + "'" ));
                }
            }
        }

        resolve_references();

        return jsoncons::make_unique<document_schema<Json>>(std::move(root_schema_), std::move(root_), std::move(subschemas_));
    }
private:
    void resolve_references()
    {
        for (auto& ref : unresolved_refs_)
        {
            auto it = schema_store_ptr_->find(ref.base_uri);
            if (it == schema_store_ptr_->end())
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
};

} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_REGISTRY_HPP
