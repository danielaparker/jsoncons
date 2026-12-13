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
    using resolve_uri_type = std::function<Json(const jsoncons::uri & /*id*/)>;

    using schema_store_type = std::map<jsoncons::uri, compiled_schema<Json>*>;
    using validator_factory_factory_type = std::function<std::unique_ptr<schema_registry<Json>>(std::unique_ptr<Json>&&,
        const evaluation_options&,schema_store_type*,const std::vector<resolve_uri_type>&,
        const std::unordered_map<std::string,bool>&)>;
    using schema_ptr_type = typename std::unique_ptr<compiled_schema<Json>>;
    using ref_validator_type = ref_validator<Json>;
    using schema_ref_type = schema_ref<Json>;
    using schema_location_type = schema_location<Json>;
    using anchor_uri_map_type = std::unordered_map<std::string,schema_uri>;

private:
    std::string spec_version_;
    std::unique_ptr<Json> root_schema_{}; // reg
    validator_factory_factory_type factory_factory_;
    evaluation_options options_;
    schema_store_type* schema_store_ptr_; // reg
    std::vector<resolve_uri_type> resolve_funcs_; // reg
    std::unordered_map<std::string,bool> vocabulary_;  // reg

    schema_ptr_type root_; // reg      
    
    // Owns external schemas
    std::vector<schema_ptr_type> subschemas_; // reg
    std::map<jsoncons::uri, Json> unknown_keywords_;  // reg 
    std::vector<schema_location_type> unresolved_refs_; // reg 
    schema_registry<Json> registry_;

public:

    schema_registry(const std::string& version, 
        std::unique_ptr<Json>&& root_schema, 
        const validator_factory_factory_type& factory_factory,
        const evaluation_options& options, 
        schema_store_type* schema_store_ptr,
        const std::vector<resolve_uri_type>& resolve_funcs)
        : spec_version_(version), root_schema_(std::move(root_schema)), factory_factory_(factory_factory), options_(options),
          schema_store_ptr_(schema_store_ptr), resolve_funcs_(resolve_funcs),
          registry_{std::move(root_schema), schema_store_ptr, resolve_funcs}
     {
        JSONCONS_ASSERT(schema_store_ptr != nullptr);
    }

    schema_registry(const std::string& version, 
        std::unique_ptr<Json>&& root_schema, 
        const validator_factory_factory_type& factory_factory,
        const evaluation_options& options, schema_store_type* schema_store_ptr,
        const std::vector<resolve_uri_type>& resolve_funcs,
        const std::unordered_map<std::string,bool>& vocabulary)
        : spec_version_(version), root_schema_(std::move(root_schema)), factory_factory_(factory_factory), options_(options),
          schema_store_ptr_(schema_store_ptr), resolve_funcs_(resolve_funcs), vocabulary_(vocabulary),
          registry_{std::move(root_schema), schema_store_ptr, resolve_funcs}
    {
        JSONCONS_ASSERT(schema_store_ptr != nullptr);
    }

    const std::unordered_map<std::string,bool>& vocabulary() const {return vocabulary_;}
    
    void save_schema(schema_ptr_type&& schema)
    {
        subschemas_.emplace_back(std::move(schema));
    }

    const std::string& schema() const
    {
        return spec_version_;
    }
    
    void build_schema() 
    {
        anchor_uri_map_type anchor_dict;
        root_ = make_schema(compilation_context<Json>(schema_uri(options_.default_base_uri())), *root_schema_, {}, anchor_dict);
    }

    void build_schema(const std::string& retrieval_uri) 
    {
        anchor_uri_map_type anchor_dict;
        root_ = make_schema(compilation_context<Json>(schema_uri(retrieval_uri)), *root_schema_, {}, anchor_dict);
    }

    const evaluation_options& options() const
    {
        return options_;
    }
    
    schema_ptr_type make_boolean_schema(const compilation_context<Json>& context, const Json& sch)
    {
        uri schema_location = context.get_base_uri();
        schema_ptr_type schema_ptr = jsoncons::make_unique<boolean_schema<Json>>( 
            schema_location, sch.template as<bool>());

        return schema_ptr;
    }

    void add_unresolved_ref(schema_location_type&& ref)
    {
        this->unresolved_refs_.push_back(std::move(ref));
    }
    
    std::unique_ptr<document_schema<Json>> get_document_schema()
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

    void add_unknown_keyword(const jsoncons::uri& uri, const Json& value)
    {
        this->unknown_keywords_.emplace(uri, value);
    }

    void insert_unknown_keyword(const schema_uri& uri, const std::string& key, const Json& value)
    {
        auto new_u = uri.append(key);
        schema_uri new_uri(new_u);

        if (new_uri.has_fragment() && !new_uri.has_plain_name()) 
        {
            // is there a reference looking for this unknown-keyword, which is thus no longer a unknown keyword but a schema
            //auto unresolved_ref = std::find_if(this->unresolved_refs_.begin(), this->unresolved_refs_.end(),
            //    [new_uri](const schema_location<Json>& pr) {return pr.base_uri == new_uri.uri();});
            if (has_unresolved_ref(new_uri))
            {
                anchor_uri_map_type anchor_dict2;
                this->save_schema(make_cross_draft_schema(compilation_context<Json>(new_uri), value, {}, anchor_dict2));
            }
            else // no, nothing ref'd it, keep for later
            {
                //file.unknown_keywords.emplace(fragment, value);
                //this->unknown_keywords_.emplace(new_uri.uri(), value);
                add_unknown_keyword(new_uri.uri(), value);
            }

            // recursively add possible subschemas of unknown keywords
            if (value.type() == json_type::object)
            {
                for (const auto& subsch : value.object_range())
                {
                    insert_unknown_keyword(new_uri, std::string(subsch.name()), subsch.value());
                }
            }
        }
    }

    std::unique_ptr<ref_validator<Json>> get_or_create_reference(const Json& schema, const schema_uri& target)
    {
        // a schema already exists
        auto it = this->schema_store_ptr_->find(target.uri());
        if (it != this->schema_store_ptr_->end())
        {
            return jsoncons::make_unique<ref_validator_type>(schema, target.uri(), (*it).second);
        }

        // referencing an unknown keyword, turn it into schema
        //
        // an unknown keyword can only be referenced by a JSONPointer,
        // not by a plain name target
        if (target.has_fragment() && !target.has_plain_name()) 
        {
            //std::string fragment = std::string(target.fragment());

            auto it2 = this->unknown_keywords_.find(target.uri());
            if (it2 != this->unknown_keywords_.end())
            {
                auto& subsch = it2->second;
                anchor_uri_map_type anchor_dict2;
                auto s = make_cross_draft_schema(compilation_context<Json>(target), subsch, {}, anchor_dict2);
                this->unknown_keywords_.erase(it2);
                auto orig = jsoncons::make_unique<ref_validator_type>(schema, target.uri(), s.get());
                this->save_schema(std::move(s));
                return orig;
            }
        }

        // get or create a ref_validator
        auto orig = jsoncons::make_unique<ref_validator_type>(schema, target.uri());
        //std::cout << "fragment: " << target.fragment() << "\n";
        //std::cout << "schema_factor_base new unresolved ref " << target.uri().string() << "\n";

        uri uri2{target.uri().base(), uri_fragment_part, target.fragment()};
        //std::cout << "uri2 " << uri2.string() << "\n";
        this->unresolved_refs_.push_back(schema_location_type{orig.get(), uri2});

        return orig;
    }

    virtual schema_ptr_type make_schema(const compilation_context<Json>& context, 
        const Json& sch, jsoncons::span<const jsoncons::string_view> keys, anchor_uri_map_type& anchor_dict) = 0;

    schema_ptr_type make_cross_draft_schema(const compilation_context<Json>& context, 
        const Json& sch, jsoncons::span<const jsoncons::string_view> keys, anchor_uri_map_type& anchor_dict)
    {
        schema_ptr_type schema_val = schema_ptr_type{};
        switch (sch.type())
        {
            case json_type::object:
            {
                auto it = sch.find("$schema");
                if (it != sch.object_range().end())
                {
                    if ((*it).value().as_string_view() == schema())
                    {
                        return make_schema(context, sch, keys, anchor_dict);
                    }
                    else
                    {
                        auto schema_registry = factory_factory_(jsoncons::make_unique<Json>(sch), options_, schema_store_ptr_, resolve_funcs_, vocabulary_);
                        schema_registry->build_schema(context.get_base_uri().string());
                        schema_val = schema_registry->get_document_schema();
                    }
                }
                else
                {
                    return make_schema(context, sch, keys, anchor_dict);
                }
                break;
            }
            case json_type::boolean:
            {
                return make_schema(context, sch, keys, anchor_dict);
            }
            default:
                JSONCONS_THROW(schema_error("Schema must be object or boolean"));
        }
        return schema_val;
    }
};

/*
    schema_registry registry_; 
    
    std::unique_ptr<document_schema<Json>> get_document_schema()
    {                        
        //std::cout << "schema_store:\n";
        //for (auto& member : *schema_store_ptr_)
        //{
        //    std::cout << "    " << member.first.string() << "\n";
        //}

        // load all external schemas that have not already been loaded           
        // new unresolved refs may be added to the end as earlier ones are resolved
        for (auto loc : registry_.unresolved_refs())
        {
            auto base_uri = loc.base_uri;
            //std::cout << "unresolved: " << base_uri.string() << "\n";
            if (schema_store_ptr_->find(base_uri) == schema_store_ptr_->end()) // registry for this file is empty
            {
                bool found = false;
                for (auto it = resolve_funcs_.begin(); it != resolve_funcs_.end() && !found; ++it)
                {
                    Json external_sch = (*it)(base_uri);

                    if (external_sch.is_object() || external_sch.is_bool())
                    {
                        anchor_uri_map_type anchor_dict2;
                        registry_.save_schema(make_cross_draft_schema(compilation_context<Json>(schema_uri(base_uri.base())), 
                            external_sch, {}, anchor_dict2));
                        found = true;
                    }
                }
                if (found)
                {
                    // Try resolving again
                    if (schema_store_ptr_->find(base_uri) == schema_store_ptr_->end()) 
                    {
                        JSONCONS_THROW(jsonschema::schema_error("Unresolved reference '" + base_uri.string() + "'"));
                    }
                }
                else
                {
                    JSONCONS_THROW(jsonschema::schema_error("Don't know how to load JSON Schema '" + base_uri.string() + "'" ));
                }
            }
        }

        registry_.resolve_references();

        return jsoncons::make_unique<document_schema<Json>>(std::move(root_schema_), std::move(root_), std::move(subschemas_));
    }
 
 
*/


} // namespace jsonschema
} // namespace jsoncons

#endif // JSONCONS_EXT_JSONSCHEMA_COMMON_SCHEMA_REGISTRY_HPP
