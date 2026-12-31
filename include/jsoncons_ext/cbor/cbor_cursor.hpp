// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_CBOR_CBOR_CURSOR_HPP
#define JSONCONS_EXT_CBOR_CBOR_CURSOR_HPP

#include <cstddef>
#include <functional>
#include <ios>
#include <memory> // std::allocator
#include <system_error>

#include <jsoncons/utility/byte_string.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/json_exception.hpp>
#include <jsoncons/json_visitor.hpp>
#include <jsoncons/ser_common.hpp>
#include <jsoncons/source.hpp>
#include <jsoncons/generic_visitor.hpp>
#include <jsoncons/staj_cursor.hpp>
#include <jsoncons_ext/cbor/cbor_parser.hpp>

namespace jsoncons { 
namespace cbor {

template <typename Source=jsoncons::binary_stream_source,typename Allocator=std::allocator<char>>
class basic_cbor_cursor : public basic_staj_cursor<char>, private virtual ser_context
{
public:
    using source_type = Source;
    using char_type = char;
    using allocator_type = Allocator;
private:
    basic_cbor_parser<Source,Allocator> parser_;
    basic_generic_staj_event_receiver<char_type,Allocator> cursor_visitor_;
    bool eof_{false};

public:
    using string_view_type = string_view;

    // Noncopyable and nonmoveable
    basic_cbor_cursor(const basic_cbor_cursor&) = delete;
    basic_cbor_cursor(basic_cbor_cursor&&) = delete;

    template <typename Sourceable>
    basic_cbor_cursor(Sourceable&& source,
        const cbor_decode_options& options = cbor_decode_options(),
        const Allocator& alloc = Allocator())
        : parser_(std::forward<Sourceable>(source), options, alloc), 
          cursor_visitor_(alloc)
    {
        parser_.cursor_mode(true);
        if (!read_done())
        {
            read_next();
        }
    }

    // Constructors that set parse error codes

    template <typename Sourceable>
    basic_cbor_cursor(Sourceable&& source, 
        std::error_code& ec)
        : basic_cbor_cursor(std::allocator_arg, Allocator(),
              std::forward<Sourceable>(source), 
              cbor_decode_options(), 
              ec)
    {
    }

    template <typename Sourceable>
    basic_cbor_cursor(Sourceable&& source, 
        const cbor_decode_options& options,
        std::error_code& ec)
        : basic_cbor_cursor(std::allocator_arg, Allocator(),
              std::forward<Sourceable>(source), 
              options, 
              ec)
    {
    }

    template <typename Sourceable>
    basic_cbor_cursor(std::allocator_arg_t, const Allocator& alloc, 
        Sourceable&& source,
        const cbor_decode_options& options,
        std::error_code& ec)
       : parser_(std::forward<Sourceable>(source), options, alloc), 
         cursor_visitor_(alloc),
         eof_(false)
    {
        parser_.cursor_mode(true);
        if (!read_done())
        {
            read_next(ec);
        }
    }

    ~basic_cbor_cursor() = default;
    
    basic_cbor_cursor& operator=(const basic_cbor_cursor&) = delete;
    basic_cbor_cursor& operator=(basic_cbor_cursor&&) = delete;

    void reset()
    {
        parser_.reset();
        cursor_visitor_.reset();
        eof_ = false;
        if (!read_done())
        {
            read_next();
        }
    }

    template <typename Sourceable>
    void reset(Sourceable&& source)
    {
        parser_.reset(std::forward<Sourceable>(source));
        cursor_visitor_.reset();
        eof_ = false;
        if (!read_done())
        {
            read_next();
        }
    }

    void reset(std::error_code& ec)
    {
        parser_.reset();
        cursor_visitor_.reset();
        eof_ = false;
        if (!read_done())
        {
            read_next(ec);
        }
    }

    template <typename Sourceable>
    void reset(Sourceable&& source, std::error_code& ec)
    {
        parser_.reset(std::forward<Sourceable>(source));
        cursor_visitor_.reset();
        eof_ = false;
        if (!read_done())
        {
            read_next(ec);
        }
    }

    bool done() const final
    {
        return parser_.done();
    }
    
    uint64_t raw_tag() const
    {
        return parser_.raw_tag();
    }

    bool is_multi_dim() const final
    {
        return parser_.is_multi_dim();
    }

    jsoncons::span<const std::size_t> extents() const final
    {
        return parser_.extents();
    }

    mdarray_order order() const final
    {
        return parser_.order();
    }

    bool is_typed_array() const final
    {
        return parser_.is_typed_array();
    }

    typed_array_tags array_tag() const
    {
        return parser_.array_tag();
    }

    jsoncons::span<uint8_t> array_buffer()
    {
        return parser_.array_buffer();
    }

    void to_end_array() final
    {
        parser_.to_end_array();
        cursor_visitor_.end_array(*this);
    }

    const staj_event& current() const final
    {
        return cursor_visitor_.event();
    }

    void read_to(basic_json_visitor<char_type>& visitor) final
    {
        std::error_code ec;
        read_to(visitor, ec);
        if (JSONCONS_UNLIKELY(ec))
        {
            JSONCONS_THROW(ser_error(ec,parser_.line(),parser_.column()));
        }
    }

    void read_to(basic_json_visitor<char_type>& visitor,
        std::error_code& ec) final
    {
        basic_generic_to_json_visitor<char_type> adaptor(visitor);
        read_to(adaptor, ec);
    }

    void read_to(basic_generic_visitor<char_type>& visitor,
        std::error_code& ec) 
    {
        if (is_begin_container(current().event_type()))
        {
            parser_.cursor_mode(false);
            parser_.mark_level(parser_.level());
            cursor_visitor_.dump(visitor, *this, ec);
            if (JSONCONS_UNLIKELY(ec))
            {
                return;
            }
            read_next(visitor, ec);
            parser_.cursor_mode(true);
            parser_.mark_level(0);
            if (current().event_type() == staj_events::begin_object)
            {
                cursor_visitor_.end_object(*this);
            }
            else
            {
                cursor_visitor_.end_array(*this);
            }
        }
        else
        {
            cursor_visitor_.dump(visitor, *this, ec);
        }
    }

    void next() final
    {
        read_next();
    }

    void next(std::error_code& ec) final
    {
        read_next(ec);
    }

    const ser_context& context() const final
    {
        return *this;
    }

    bool eof() const
    {
        return eof_;
    }

    std::size_t line() const final
    {
        return parser_.line();
    }

    std::size_t column() const final
    {
        return parser_.column();
    }

    friend
    staj_filter_view operator|(basic_cbor_cursor& cursor, 
        std::function<bool(const staj_event&, const ser_context&)> pred)
    {
        return staj_filter_view(cursor, pred);
    }

private:

    bool read_done() const
    {
        return parser_.done();
    }

    void read_next()
    {
        std::error_code ec;
        read_next(ec);
        if (JSONCONS_UNLIKELY(ec))
        {
            JSONCONS_THROW(ser_error(ec,parser_.line(),parser_.column()));
        }
    }

    void read_next(std::error_code& ec)
    {
        parser_.restart();
        while (!parser_.stopped())
        {
            parser_.parse(cursor_visitor_, ec);
            if (JSONCONS_UNLIKELY(ec)) {return;}
        }
    }

    void read_next(basic_json_visitor<char_type>& visitor, std::error_code& ec)
    {
        {
            struct resource_wrapper
            {
                basic_generic_staj_event_receiver<char_type,Allocator>& adaptor;
                basic_json_visitor<char_type>& original;

                resource_wrapper(basic_generic_staj_event_receiver<char_type,Allocator>& adaptor,
                                 basic_json_visitor<char_type>& visitor)
                    : adaptor(adaptor), original(adaptor.destination())
                {
                    adaptor.destination(visitor);
                }

                ~resource_wrapper()
                {
                    adaptor.destination(original);
                }
            } wrapper(cursor_visitor_, visitor);

            parser_.restart();
            while (!parser_.stopped())
            {
                parser_.parse(cursor_visitor_, ec);
                if (JSONCONS_UNLIKELY(ec))
                {
                    return;
                }
            }
        }
    }

    void read_next(basic_generic_visitor<char_type>& visitor, std::error_code& ec)
    {
        parser_.restart();
        while (!parser_.stopped())
        {
            parser_.parse(visitor, ec);
            if (JSONCONS_UNLIKELY(ec))
            {
                return;
            }
        }
    }
protected:
void read_typed_array_impl(typed_array_receiver& receiver) override
    {
        if (is_typed_array())
        {
            switch (array_tag())
            {
                case typed_array_tags::int8:
                {
                    receiver.receive(
                        typed_array_cast<const int8_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::uint8:
                {
                    receiver.receive(
                        typed_array_cast<const uint8_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::int16:
                {
                    receiver.receive(
                        typed_array_cast<const int16_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::uint16:
                {
                    receiver.receive(
                        typed_array_cast<const uint16_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::int32:
                {
                    receiver.receive(
                        typed_array_cast<const int32_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::uint32:
                {
                    receiver.receive(
                        typed_array_cast<const uint32_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::int64:
                {
                    receiver.receive(
                        typed_array_cast<const int64_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::uint64:
                {
                    receiver.receive(
                        typed_array_cast<const uint64_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::half_float: // Legacy behaviour, needs to be changed to write to a floating point dest
                {
                    receiver.receive(
                        typed_array_cast<uint16_t>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::float32:
                {
                    receiver.receive(
                        typed_array_cast<const float>(
                            array_buffer()));
                    break;
                }
                case typed_array_tags::float64:
                {
                    receiver.receive(
                        typed_array_cast<const double>(
                            array_buffer()));
                    break;
                }
            }

            to_end_array();
        }
    }
};

using cbor_stream_cursor = basic_cbor_cursor<jsoncons::binary_stream_source>;
using cbor_bytes_cursor = basic_cbor_cursor<jsoncons::bytes_source>;

} // namespace cbor
} // namespace jsoncons

#endif

