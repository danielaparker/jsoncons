// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_TYPED_ARRAY_HPP
#define JSONCONS_TYPED_ARRAY_HPP

#include <array> // std::array
#include <cstddef>
#include <cstdint>
#include <functional> // std::function
#include <ios>
#include <system_error>

#include <jsoncons/utility/number_writers.hpp>
#include <jsoncons/json_parser.hpp>
#include <jsoncons/json_visitor.hpp>
#include <jsoncons/json_error.hpp>
#include <jsoncons/ser_common.hpp>
#include <jsoncons/sink.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <jsoncons/utility/binary.hpp>
#include <jsoncons/utility/conversion.hpp>
#include <jsoncons/utility/function_objects.hpp>

namespace jsoncons {

class slice
{
    static constexpr size_t npos = size_t(-1);

    size_t start_;
    size_t stop_;
    size_t step_;
public:
    constexpr explicit slice(size_t start = npos, size_t stop = npos, size_t step=1)
        : start_(start), stop_(stop), step_(step)
    {
    }

    slice(const slice& other) = default;
    slice(slice&& other) = default;

    slice& operator=(const slice& other) = default;
    slice& operator=(slice&& other) = default;

    size_t start(size_t origin) const
    {
        return start_ == npos ? origin : start_;
    }

    size_t stop(size_t origin, size_t n) const
    {
        return stop_ == npos ? (origin+n) : stop_;
    }
    size_t step() const
    {
        return step_;
    }

    size_t length(size_t origin, size_t n) const
    {
        size_t y = stop(origin, n);
        size_t x = start(origin);

        assert(y >= x);
        size_t w = y - x;
        return w/step_ + (w % step_ != 0);
    }
};

enum class mdarray_order {row_major, column_major};

inline
jsoncons::expected<std::size_t,std::errc> calculate_mdarray_size(jsoncons::span<const std::size_t> extents)
{
    using result_type = jsoncons::expected<std::size_t,std::errc>;

    if (extents.empty())
    {
        return result_type(0);
    }
    std::size_t n = extents[0];
    for (std::size_t i = 1; i < extents.size(); ++i)
    {
        if (extents[i] == 0 || JSONCONS_UNLIKELY(n > (std::numeric_limits<std::size_t>::max)()/extents[i]))
        {
            return result_type(jsoncons::unexpect, std::errc::value_too_large);
        }
        n *= extents[i];
    }
    return n;
}

class typed_array_receiver
{
public:
    virtual ~typed_array_receiver() = default;

    virtual void receive(span<const int8_t> data) = 0;
    virtual void receive(span<const uint8_t> data) = 0;
    virtual void receive(span<const int16_t> data) = 0;
    virtual void receive(span<const uint16_t> data) = 0;
    virtual void receive(half_arg_t, span<const uint16_t> data) = 0;
    virtual void receive(span<const int32_t> data) = 0;
    virtual void receive(span<const uint32_t> data) = 0;
    virtual void receive(span<const int64_t> data) = 0;
    virtual void receive(span<const uint64_t> data) = 0;
    virtual void receive(span<const float> data) = 0;
    virtual void receive(span<const double> data) = 0;
};

template <typename T>
class typed_array_receiver_impl final
    : public typed_array_receiver
{
    using value_type = typename T::value_type;

    T& v_;

    template <typename U>
    void receive_impl(span<const U> data)
    {
        receive_impl_(
            typename std::is_same<value_type,U>::type{},
            data);
    }

    template <typename U>
    void receive_impl_(std::true_type, span<const U> data)
    {
        v_.resize(data.size());

        if (!data.empty())
        {
            std::memcpy(v_.data(), data.data(),
                        data.size()*sizeof(U));
        }
    }

    template <typename U>
    void receive_impl_(std::false_type, span<const U> data)
    {
        v_.clear();
        v_.reserve(data.size());

        for (auto item : data)
        {
            v_.push_back(static_cast<value_type>(item));
        }
    }

    void receive_impl(half_arg_t, span<const uint16_t> data)
    {
        receive_impl_(
            typename std::integral_constant<bool, std::is_same<value_type,float>::value || std::is_same<value_type,double>::value>::type(),
            half_arg,
            data);
    }

    void receive_impl_(std::true_type, half_arg_t, span<const uint16_t> data)
    {
        using value_type = typename T::value_type;
        v_.resize(data.size());

        for (auto item : data)
        {
            v_.push_back(static_cast<value_type>(binary::decode_half(item)));
        }
    }

    void receive_impl_(std::false_type, half_arg_t, span<const uint16_t>)
    {
        v_.clear();
    }
public:
    explicit typed_array_receiver_impl(T& v)
        : v_(v)
    {
    }

    void receive(span<const int8_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const uint8_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const int16_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const uint16_t> data) override
    {
        receive_impl(data);
    }

    void receive(half_arg_t, span<const uint16_t> data) override
    {
        receive_impl(half_arg, data);
    }

    void receive(span<const int32_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const uint32_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const int64_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const uint64_t> data) override
    {
        receive_impl(data);
    }

    void receive(span<const float> data) override
    {
        receive_impl(data);
    }

    void receive(span<const double> data) override
    {
        receive_impl(data);
    }
};

} // namespace jsoncons

#endif // JSONCONS_TYPED_ARRAY_HPP

