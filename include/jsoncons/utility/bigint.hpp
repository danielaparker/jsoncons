// Copyright 2018 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_BIGINT_HPP
#define JSONCONS_UTILITY_BIGINT_HPP

#include <algorithm> // std::max, std::min, std::reverse
#include <cassert> // assert
#include <climits>
#include <cmath> // std::fmod
#include <cstdint>
#include <cstring> // std::memcpy
#include <ostream>
#include <limits> // std::numeric_limits
#include <memory> // std::allocator
#include <string> // std::string
#include <system_error> 
#include <type_traits> // std::enable_if
#include <vector> // std::vector
#include <limits> // std::numeric_limits

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/more_type_traits.hpp>
#include <jsoncons/utility/bignum_error.hpp>
#include <jsoncons/utility/number_writers.hpp>
#include <jsoncons/utility/allocator_holder.hpp>

namespace jsoncons {

namespace detail {

// bits per digit in the given radix times 1024
// Rounded up to avoid underallocation.
JSONCONS_INLINE_CONSTEXPR uint64_t bits_per_digit[] = { 0, 0,
    1024, 1624, 2048, 2378, 2648, 2875, 3072, 3247, 3402, 3543, 3672,
    3790, 3899, 4001, 4096, 4186, 4271, 4350, 4426, 4498, 4567, 4633,
    4696, 4756, 4814, 4870, 4923, 4975, 5025, 5074, 5120, 5166, 5210,
    5253, 5295};

} // namespace detail

template <typename Allocator>
class basic_bigint;

template <typename CharT, typename Allocator>
to_bignum_result<CharT> to_bigint(const CharT* data, std::size_t length,
    basic_bigint<Allocator>& value, const Allocator& alloc);

template <typename CharT>
to_bignum_result<CharT> to_bigint(const CharT* data, std::size_t length,
    basic_bigint<std::allocator<uint64_t>>& value);

/*
This implementation is based on Chapter 2 and Appendix A of
Ammeraal, L. (1996) Algorithms and Data Structures in C++,
Chichester: John Wiley.

*/


template <typename Allocator = std::allocator<uint64_t>>
class basic_bigint
    : private allocator_holder<typename std::allocator_traits<Allocator>:: template rebind_alloc<uint64_t>>
{
public:
    using allocator_type = Allocator;
    using word_allocator_type = typename std::allocator_traits<Allocator>:: template rebind_alloc<uint64_t>;
    using allocator_traits_type = std::allocator_traits<word_allocator_type>;
    using size_type = typename std::allocator_traits<word_allocator_type>::size_type;
    using ssize_type = typename std::make_signed<size_type>::type;
    using word_type = uint64_t;
    using dword_type = jsoncons::uint128;
    static constexpr word_type max_word = (std::numeric_limits<word_type>::max)();
    static constexpr size_type word_bits = sizeof(word_type) * 8;  // Number of bits
    static constexpr size_type word_half_bits = word_bits/2;
    static constexpr word_type word_twos_complement = 0x8000000000000000ULL;
    static constexpr size_type inlined_capacity = 2;
private:
    using allocator_base = allocator_holder<word_allocator_type>;

    size_type size_{0};
    word_type local_[inlined_capacity];
    size_type capacity_{inlined_capacity};
    word_type* data_{local_};
    bool is_negative_{false};
public:

    static constexpr size_type npos = size_type(-1);

    static constexpr uint16_t word_length = 8; // Use multiples of word_length words
    static constexpr word_type r_mask = (word_type(1) << word_half_bits) - 1;
    static constexpr word_type l_mask = max_word - r_mask;
    static constexpr word_type l_bit = max_word - (max_word >> 1);
    static constexpr word_type max_word_type_div_10 = (std::numeric_limits<word_type>::max)()/10u ;
    static constexpr word_type max_word_type_div_16 = (std::numeric_limits<word_type>::max)()/16u ;
    static constexpr word_type max_unsigned_power_10 = 10000000000000000000u; // max_unsigned_power_10 = ::pow(10, imax_unsigned_power_10)
    static constexpr size_type imax_unsigned_power_10 = 19u;
    static constexpr word_type max_unsigned_power_16 = 1152921504606846976u; // max_unsigned_power_16 = ::pow(16, imax_unsigned_power_16)
    static constexpr size_type imax_unsigned_power_16 = 15;

public:
    basic_bigint() = default;

    explicit basic_bigint(const allocator_type& alloc)
        : allocator_base(word_allocator_type(alloc))
    {
    }

    template <typename CharT>
    explicit basic_bigint(const CharT* s, const Allocator& alloc = Allocator())
        : allocator_base(word_allocator_type(alloc))
    {
        auto r = jsoncons::to_bigint(s, std::char_traits<CharT>::length(s), *this, alloc);
        if (r.ec != bignum_errc{})
        {
            JSONCONS_THROW(std::system_error((int)r.ec, std::system_category()));
        }
    }

    basic_bigint(bool is_negative, jsoncons::span<const uint8_t> magnitude, const Allocator& alloc = Allocator())
        : allocator_base(word_allocator_type(alloc))
    {
        from_sign_magnitude(is_negative, magnitude.data(), magnitude.size(), *this);
    }

    template <typename CharT>
    basic_bigint(const CharT* s, size_type length, const Allocator& alloc = Allocator())
        : allocator_base(word_allocator_type(alloc))
    {
        auto r = jsoncons::to_bigint(s, length, *this, alloc);
        if (r.ec != bignum_errc{})
        {
            JSONCONS_THROW(std::system_error((int)r.ec, std::system_category()));
        }
    }

    template <typename Integer>
    basic_bigint(Integer n, const Allocator& alloc = Allocator(),
        typename std::enable_if<
            std::is_integral<Integer>::value &&
            std::is_unsigned<Integer>::value>::type* = nullptr)
        : allocator_base(word_allocator_type(alloc))
    {
        local_[0] = static_cast<word_type>(n);
        size_ = n == 0 ? 0 : 1;
    }

    template <typename Integer>
    basic_bigint(Integer n, const Allocator& alloc = Allocator(),
        typename std::enable_if<
            std::is_integral<Integer>::value &&
            std::is_signed<Integer>::value>::type* = nullptr)
        : allocator_base(word_allocator_type(alloc))
    {
        is_negative_ = n < 0;

        local_[0] = is_negative_
            ? word_type(0) - static_cast<word_type>(n)
            : static_cast<word_type>(n);

        size_ = n == 0 ? 0 : 1;
    }

    template <typename StringViewLike,typename=typename std::enable_if<ext_traits::is_string_or_string_view<StringViewLike>::value>::type>
    basic_bigint(const StringViewLike& s)
    {
        auto r = jsoncons::to_bigint(s.data(), s.size(), *this);
        if (r.ec != bignum_errc{})
        {
            JSONCONS_THROW(std::system_error((int)r.ec, std::system_category()));
        }
    }

    // 1. Copy constructor
    basic_bigint(const basic_bigint& other)
        : allocator_base(allocator_traits_type::select_on_container_copy_construction(other.allocator()))
    {
        copy_from(other);
    }

    // 2. Allocator-extended copy constructor
    basic_bigint(const basic_bigint& other, const Allocator& alloc)
        : allocator_base(alloc)
    {
        copy_from(other);
    }

    // 3. Move constructor (always O(1), truly noexcept)
    basic_bigint(basic_bigint&& other) noexcept
        : allocator_base(std::move(other.allocator()))
    {
        steal_from(other);
    }

    // 4. Allocator-extended move constructor (conditionally noexcept)
    basic_bigint(basic_bigint&& other, const Allocator& alloc)
        noexcept(allocator_traits_type::is_always_equal::value)
        : allocator_base(alloc)
    {
        if (!other.is_allocated() || this->allocator() == other.allocator())
        {
            steal_from(other);
        }
        else
        {
            copy_from(other);
        }
    }

    basic_bigint& operator=(const basic_bigint& other)
    {
        if (this != &other)
        {
            if (allocator_traits_type::
                    propagate_on_container_copy_assignment::value)
            {
                if (this->allocator() != other.allocator())
                {
                    destroy();
                }

                this->allocator() = other.allocator();
            }

            copy_from(other);
        }
        return *this;
    }

    basic_bigint& operator=(basic_bigint&& other)
    {
        if (this != &other)
        {
            if (other.is_allocated() &&
                this->allocator() == other.allocator())
            {
                destroy();
                move_from(other);
            }
            else
            {
                copy_from(other);
                other.size_ = 0;
                other.is_negative_ = false;
            }
        }

        return *this;
    }

    void swap(basic_bigint& other)
    {
        if (this != &other)
        {
            JSONCONS_ASSERT(
                this->allocator() == other.allocator());

            swap_storage(other);
        }
    }

    ~basic_bigint() noexcept
    {
        destroy();
    }

    allocator_type get_allocator() const
    {
        return allocator_type(this->allocator());
    }

    basic_bigint& operator&=(const basic_bigint& a)
    {
        const size_type old_length = size();
        const size_type new_length = (std::min)(old_length, a.size());

        if (new_length != old_length)
        {
            resize(new_length);
        }

        if (new_length > 0)
        {
            const word_type* first = data_;
            word_type* p = (data_+size_) - 1;
            const word_type* q = a.data_ + size() - 1;

            while ( p >= first )
            {
                *p-- &= *q--;
            }

            if (old_length > new_length)
            {
                if (is_allocated())
                {
                    std::memset(data_ + new_length, 0, size_type((old_length - new_length)*sizeof(word_type)));
                }
                else
                {
                    JSONCONS_ASSERT(new_length <= inlined_capacity);
                    for (size_type i = new_length; i < inlined_capacity; ++i)
                    {
                        local_[i] = 0;
                    }
                }
            }
        }

        reduce();

        return *this;
    }

    bool is_negative() const
    {
        return is_negative_;
    }

    bool is_odd() const 
    {
        return size_ == 0 ? false : ((data_[0] & 1) == 1);
    }

    bool is_even() const 
    {
        return !is_odd();
    }

    int signum() const
    {
        return is_negative() ? -1 : (*this > 0 ? 1 : 0); 
    }

    void set_negative(bool value) 
    {
        is_negative_ = value;
    }

    int compare_half(const basic_bigint<Allocator>& y) const
    {
        size_type y_len = y.size();
        size_type len = size_;
        if (len == 0)
            return y_len == 0 ? 0 : -1;
        if (len > y_len)
            return 1;
        if (len < y_len - 1)
            return -1;

        std::size_t y_start = y_len - 1;
        word_type carry = 0;
        if (len != y_len) { // len == y_len - 1
            if (y[y_start] == word_type(1)) {
                --y_start;
                carry = word_twos_complement;
            } else
                return -1;
        }

        // compare values with right-shifted values of y,
        // carrying shifted-out bits across words
        for (std::size_t i = len, j = y_start; i-- > 0; --j) 
        {
            word_type bv = y[j];
            word_type hb = ((bv >> 1) + carry);
            word_type v = (*this)[i];
            if (v != hb)
                return v < hb ? -1 : 1;
            carry = (bv & word_type(1)) << 63; // carry will be either word_twos_complement or 0
        }
        return carry == 0 ? 0 : -1;
    }

    template <typename CharT>
    static basic_bigint<Allocator> parse_radix(const CharT* data, size_type length, uint8_t radix)
    {
        if (!(radix >= 2 && radix <= 16u))
        {
            JSONCONS_THROW(std::runtime_error("Unsupported radix"));
        }

        bool neg;
        if (*data == '-')
        {
            neg = true;
            data++;
            --length;
        }
        else
        {
            neg = false;
        }

        basic_bigint<Allocator> v = 0;
        for (size_type i = 0; i < length; i++)
        {
            CharT c = data[i];
            word_type d;
            switch (c)
            {
                case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                    d = (word_type)(c - '0');
                    break;
                case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    d = (word_type)(c - ('a' - 10u));
                    break;
                case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                    d = (word_type)(c - ('A' - 10u));
                    break;
                default:
                    JSONCONS_THROW(std::runtime_error(std::string("Invalid digit in radix ") + std::to_string(radix) + ": \'" + (char)c + "\'"));
            }
            if (d >= radix)
            {
                JSONCONS_THROW(std::runtime_error(std::string("Invalid digit in radix ") + std::to_string(radix) + ": \'" + (char)c + "\'"));
            }
            v *= radix;
            v += d;
        }

        if ( neg )
        {
            v.set_negative(true);
        }
        return v;
    }

    static void from_sign_magnitude(bool is_negative, const uint8_t* bytes, size_type n, basic_bigint<Allocator>& value)
    {
        static const double radix_log2 = std::log2(next_power_of_two(256));
        // Estimate how big the result will be, so we can pre-allocate it.
        double bits = radix_log2 * n;
        double big_digits = std::ceil(bits / 64.0);
        //std::cout << "ESTIMATED: " << big_digits << "\n";

        value.reserve(static_cast<size_type>(big_digits));

        for (size_type i = 0; i < n; i++)
        {
            value *= 256;
            value += (word_type)(bytes[i]);
        }
        //std::cout << "ACTUAL: " << value.size() << "\n";

        if (is_negative)
        {
            value.set_negative(true);
        }
    }

    // operators

    bool operator!() const
    {
        return size() == 0 ? true : false;
    }

    basic_bigint operator-() const
    {
        basic_bigint<Allocator> v(*this);
        v.set_negative(!v.is_negative());
        return v;
    }

    template <typename IntegerType>
    typename std::enable_if<
        ext_traits::is_signed_integer<IntegerType>::value &&
        sizeof(IntegerType) <= sizeof(word_type),
        basic_bigint<Allocator>&>::type
    operator+=(IntegerType y)
    {
        if (y == 0)
        {
            return *this;
        }

        const bool y_negative = y < 0;

        const word_type magnitude = y_negative
            ? word_type(0) - static_cast<word_type>(y)
            : static_cast<word_type>(y);

        if (is_negative() == y_negative)
        {
            add_magnitude(magnitude);
        }
        else
        {
            basic_bigint<Allocator> v(magnitude, get_allocator());
            v.set_negative(is_negative());
            return *this -= v;
        }

        return *this;
    }

    template <typename IntegerType>
    typename std::enable_if<
        ext_traits::is_unsigned_integer<IntegerType>::value &&
        sizeof(IntegerType) <= sizeof(word_type),
        basic_bigint<Allocator>&>::type
    operator+=(IntegerType y)
    {
        if (is_negative())
        {
            return *this -= -basic_bigint<Allocator>(y, get_allocator());
        }

        add_magnitude(static_cast<word_type>(y));
        return *this;
    }

    basic_bigint& operator+=( const basic_bigint& y )
    {
        if ( is_negative() != y.is_negative())
            return *this -= -y;

        word_type d;
        word_type carry = 0;

        resize( (std::max)(y.size(), size_) + 1 );

        const size_t this_size = size_;
        const size_t y_size = y.size();
        for (size_type i = 0; i < y_size; i++ )
        {
            d = (*this)[i] + carry;
            carry = d < carry;
            (*this)[i] = d + y[i];
            if ((*this)[i] < d)
                carry = 1;
        }
        for (size_type i = y_size; i < this_size && carry != 0; i++ )
        {
            d = (*this)[i] + carry;
            carry = d < carry;
            (*this)[i] = d;
        }
        reduce();
        return *this;
    }

    basic_bigint& operator-=(const basic_bigint& y)
    {
        if ( is_negative() != y.is_negative())
            return *this += -y;
        if ( (!is_negative() && y > *this) || (is_negative() && y < *this) )
            return *this = -(y - *this);
        word_type borrow = 0;
        word_type d;
        const size_type this_size = size_;
        const size_type y_size = y.size();

        for (size_type i = 0; i < y_size; i++ )
        {
            d = (*this)[i] - borrow;
            borrow = d > (*this)[i];
            (*this)[i] = d - y[i];
            if ( (*this)[i] > d )
                borrow = 1;
        }
        for (size_type i = y_size; i < this_size && borrow != 0; i++ )
        {
            d = (*this)[i] - borrow;
            borrow = d > (*this)[i];
            (*this)[i] = d;
        }
        reduce();
        return *this;
    }

    template <typename IntegerType>
    typename std::enable_if<ext_traits::is_signed_integer<IntegerType>::value, basic_bigint<Allocator>&>::type
    operator*=(IntegerType y)
    {
        *this *= word_type(y < 0 ? -y : y);
        if ( y < 0 )
            set_negative(!is_negative());
        return *this;
    }

    template <typename IntegerType>
    typename std::enable_if<ext_traits::is_unsigned_integer<IntegerType>::value, basic_bigint<Allocator>&>::type
    operator*=(IntegerType m)
    {
        size_type len = size_;
        if (len == 0 || m == 0)
        {
            resize(0);
            return *this;
        }

        dword_type carry = 0;
        size_t i = 0;
        for (; i < len; ++i) {
            dword_type x = dword_type((*this)[i]) * m + carry;
            (*this)[i] = static_cast<word_type>(x);
            carry = x >> 64;
        }

        if (carry)
        {
            resize(len+1);
            (*this)[i] = static_cast<word_type>(carry);
        }
 
        return *this;
    }
 
    basic_bigint& operator*=(basic_bigint y) 
    {
        if (size_ == 0 || y.size() == 0)
        {
            return *this = 0;
        }

        bool difSigns = is_negative() != y.is_negative();
        const size_type y_size = y.size();
        if ( size_ + y_size == 2 ) // size() = y.size() = 1
        {
            word_type a = (*this)[0], b = y[0];
            (*this)[0] = a * b;
            if ( (*this)[0] / a != b )
            {
                resize(2);
                DDproduct( a, b, (*this)[1], (*this)[0] );
            }
            set_negative(difSigns);
            return *this;
        }

        if ( size_ == 1 )  //  && y.size() > 1
        {
            word_type digit = (*this)[0];
            *this = y;
            *this *= digit;
        }
        else
        {
            if (y.size() == 1)
            {
                *this *= y[0];
            }
            else
            {
                size_type lenProd = size_ + y.size();
                word_type sumHi = 0, sumLo, hi, lo,
                sumLo_old, sumHi_old, carry=0;
                basic_bigint<Allocator> x = *this;
                resize( lenProd ); // Give *this length lenProd

                for (size_type i = 0; i < lenProd; i++ )
                {
                    sumLo = sumHi;
                    sumHi = carry;
                    carry = 0;
                    for (size_type jA=0; jA < x.size(); jA++)
                    {
                        if (JSONCONS_LIKELY(i >= jA))
                        {
                            size_type jB = i - jA;
                            if (jB < y.size())
                            {
                                DDproduct( x[jA], y[jB], hi, lo );
                                sumLo_old = sumLo;
                                sumHi_old = sumHi;
                                sumLo += lo;
                                if ( sumLo < sumLo_old )
                                    sumHi++;
                                sumHi += hi;
                                carry += (sumHi < sumHi_old);
                            }
                        }
                    }
                    (*this)[i] = sumLo;
                }
            }
        }
       reduce();
       set_negative(difSigns);
       return *this;
    }

    basic_bigint& operator/=( const basic_bigint& divisor )
    {
        basic_bigint<Allocator> r;
        divide( divisor, *this, r, false );
        return *this;
    }

    basic_bigint& operator%=( const basic_bigint& divisor )
    {
        basic_bigint<Allocator> q;
        divide( divisor, q, *this, true );
        return *this;
    }

    basic_bigint& operator<<=(size_type k)
    {
        size_type q = k / word_bits;
        if ( q ) // Increase storage size by q:
        {
            resize(size_ + q);
            for (size_type i = size_; i-- > 0; )
                (*this)[i] = ( i < q ? 0 : (*this)[i - q]);
            k %= word_bits;
        }
        if ( k )  // 0 < k < word_bits:
        {
            size_type k1 = word_bits - k;
            word_type mask = (word_type(1) << k) - word_type(1);
            resize( size_ + 1 );
            for (size_type i = size_; i-- > 0; )
            {
                (*this)[i] <<= k;
                if ( i > 0 )
                    (*this)[i] |= ((*this)[i-1] >> k1) & mask;
            }
        }
        reduce();
        return *this;
    }

    basic_bigint& operator>>=(size_type k)
    {
        size_type q = k / word_bits;
        if ( q >= size_)
        {
            resize( 0 );
            return *this;
        }
        if (q > 0)
        {
            memmove( data_, data_+q, size_type((size_ - q)*sizeof(word_type)) );
            resize( size_type(size_ - q) );
            k %= word_bits;
            if ( k == 0 )
            {
                reduce();
                return *this;
            }
        }

        size_type n = size_type(size_ - 1);
        ssize_type k1 = word_bits - k;
        word_type mask = (word_type(1) << k) - 1;
        for (size_type i = 0; i <= n; i++)
        {
            (*this)[i] >>= k;
            if ( i < n )
                (*this)[i] |= (((*this)[i+1] & mask) << k1);
        }
        reduce();
        return *this;
    }

    basic_bigint& operator++()
    {
        *this += 1;
        return *this;
    }

    basic_bigint<Allocator> operator++(int)
    {
        basic_bigint<Allocator> old = *this;
        ++(*this);
        return old;
    }

    basic_bigint& operator--()
    {
        *this -= 1;
        return *this;
    }

    basic_bigint<Allocator> operator--(int)
    {
        basic_bigint<Allocator> old = *this;
        --(*this);
        return old;
    }

    basic_bigint& operator|=( const basic_bigint& a )
    {
        if (a.size() > 0)
        {
            if ( size_ < a.size())
            {
                resize( a.size());
            }

            const word_type* qfirst = a.data_;
            const word_type* q = (a.data_ + a.size()) - 1;
            word_type* p = data_ + a.size() - 1;

            while (q >= qfirst)
            {
                *p-- |= *q--;
            }
            reduce();
        }

        return *this;
    }

    basic_bigint& operator^=( const basic_bigint& a )
    {
        if (a.size() > 0)
        {
            if (size_ < a.size())
            {
                resize(a.size());
            }

            const word_type* qfirst = a.data();
            const word_type* q = (a.data() + a.size()) - 1;
            word_type* p = (data_ + a.size()) - 1;

            while (q >= qfirst)
            {
                *p-- ^= *q--;
            }
            reduce();
        }

        return *this;
    }

    explicit operator bool() const
    {
       return size() != 0 ? true : false;
    }

    template <typename Integer, typename = typename std::enable_if<std::is_integral<Integer>::value && sizeof(Integer) <= sizeof(int64_t)>::type>
    explicit operator Integer() const
    {
        Integer x = 0;
        if (size_ > 0)
        {
            x = static_cast<Integer>((*this)[0]);
        }

        return is_negative() ? x*(-1) : x;
    }

    explicit operator double() const
    {
        double x = 0.0;
        double factor = 1.0;
        double values = (double)max_word + 1.0;

        const word_type* p = data_;
        const word_type* pEnd = data_ + size_;
        while ( p < pEnd )
        {
            x += *p*factor;
            factor *= values;
            ++p;
        }

       return is_negative() ? -x : x;
    }

    explicit operator long double() const
    {
        long double x = 0.0;
        long double factor = 1.0;
        long double values = (long double)max_word + 1.0;

        const word_type* p = data_;
        const word_type* pEnd = data_ + size_;
        while ( p < pEnd )
        {
            x += *p*factor;
            factor *= values;
            ++p;
        }

       return is_negative() ? -x : x;
    }

    template <typename Alloc>
    void write_bytes_be(int& signum, std::vector<uint8_t,Alloc>& data) const
    {
        basic_bigint<Allocator> n(*this);
        signum = (n < 0) ? -1 : (n > 0 ? 1 : 0); 

        basic_bigint<Allocator> divisor(256);

        while (n >= 256)
        {
            basic_bigint<Allocator> q;
            basic_bigint<Allocator> r;
            n.divide(divisor, q, r, true);
            n = q;
            data.push_back((uint8_t)(word_type)r);
        }
        if (n >= 0)
        {
            data.push_back((uint8_t)(word_type)n);
        }

        std::reverse(data.begin(),data.end());
    }

    std::string to_string() const
    {
        std::string s;
        append_to_string(s);
        return s;
    }

    template <typename Ch,typename Traits,typename Alloc>
    void append_to_string(std::basic_string<Ch,Traits,Alloc>& buf) const
    {
        if (is_zero())
        {
            buf.push_back('0');
            return;
        }
        if (is_negative())
        {
            buf.push_back('-');
        }
        std::size_t pos = buf.size();
        basic_bigint<Allocator> v(*this);

        size_type len = (v.size() * word_bits / 3) + 2;
        buf.reserve(len);

        if ( v.size() == 0 )
        {
            buf.push_back('0');
        }
        else
        {
            word_type r;
            basic_bigint<Allocator> R(get_allocator());
            basic_bigint<Allocator> LP10(max_unsigned_power_10, get_allocator()); 

            do
            {
                v.divide( LP10, v, R, true );

                r = (R.size() ? R[0] : 0);
                for ( size_type j=0; j < imax_unsigned_power_10; j++ )
                {
                    buf.push_back(char(r % 10u + '0'));
                    r /= 10u;
                    if ( r + v.size() == 0 )
                        break;
                }
            } 
            while ( v.size() > 0);

            std::reverse(buf.begin()+pos,buf.end());
        }
    }

    std::string to_string_hex() const
    {
        std::string s;
        write_string_hex(s);
        return s;
    }

    template <typename Ch,typename Traits,typename Alloc>
    void write_string_hex(std::basic_string<Ch,Traits,Alloc>& data) const
    {


        basic_bigint<Allocator> v(*this);

        size_type len = (v.size() * basic_bigint<Allocator>::word_bits / 3) + 2;
        data.reserve(len);

        if ( v.size() == 0 )
        {
            data.push_back('0');
        }
        else
        {
            word_type r;
            basic_bigint<Allocator> R;
            basic_bigint<Allocator> LP10 = max_unsigned_power_16; // LP10 = max_unsigned_power_16 = ::pow(16, imax_unsigned_power_16)
            do
            {
                v.divide( LP10, v, R, true );
                r = (R.size() ? R[0] : 0);
                for ( size_type j=0; j < imax_unsigned_power_16; j++ )
                {
                    uint8_t c = r % 16u;
                    data.push_back((c < 10u) ? ('0' + c) : ('A' - 10u + c));
                    r /= 16u;
                    if ( r + v.size() == 0 )
                        break;
                }
            } 
            while (v.size() > 0);

            if (is_negative())
            {
                data.push_back('-');
            }
            std::reverse(data.begin(),data.end());
        }
    }

//  Global Operators

    friend bool operator==( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
        return x.compare(y) == 0 ? true : false;
    }

    friend bool operator==( const basic_bigint& x, int y ) noexcept
    {
        return x.compare(y) == 0 ? true : false;
    }

    friend bool operator!=( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
        return x.compare(y) != 0 ? true : false;
    }

    friend bool operator!=( const basic_bigint& x, int y ) noexcept
    {
        return x.compare(basic_bigint<Allocator>(y)) != 0 ? true : false;
    }

    friend bool operator<( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
       return x.compare(y) < 0 ? true : false;
    }

    friend bool operator<( const basic_bigint& x, int64_t y ) noexcept
    {
       return x.compare(y) < 0 ? true : false;
    }

    friend bool operator>( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
        return x.compare(y) > 0 ? true : false;
    }

    friend bool operator>( const basic_bigint& x, int y ) noexcept
    {
        return x.compare(basic_bigint<Allocator>(y)) > 0 ? true : false;
    }

    friend bool operator<=( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
        return x.compare(y) <= 0 ? true : false;
    }

    friend bool operator<=( const basic_bigint& x, int y ) noexcept
    {
        return x.compare(y) <= 0 ? true : false;
    }

    friend bool operator>=( const basic_bigint& x, const basic_bigint& y ) noexcept
    {
        return x.compare(y) >= 0 ? true : false;
    }

    friend bool operator>=( const basic_bigint& x, int y ) noexcept
    {
        return x.compare(y) >= 0 ? true : false;
    }

    friend basic_bigint<Allocator> operator+( basic_bigint x, const basic_bigint& y )
    {
        return x += y;
    }

    friend basic_bigint<Allocator> operator+( basic_bigint x, int64_t y )
    {
        return x += y;
    }

    friend basic_bigint<Allocator> operator-( basic_bigint x, const basic_bigint& y )
    {
        return x -= y;
    }

    friend basic_bigint<Allocator> operator-( basic_bigint x, int64_t y )
    {
        return x -= y;
    }

    friend basic_bigint<Allocator> operator*( int64_t x, const basic_bigint& y )
    {
        return basic_bigint<Allocator>(y) *= x;
    }

    friend basic_bigint<Allocator> operator*( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x *= y;
    }

    friend basic_bigint<Allocator> operator*( basic_bigint<Allocator> x, int64_t y )
    {
        return x *= y;
    }

    friend basic_bigint<Allocator> operator/( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x /= y;
    }

    friend basic_bigint<Allocator> operator/( basic_bigint<Allocator> x, int y )
    {
        return x /= y;
    }

    friend basic_bigint<Allocator> operator%( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x %= y;
    }

    friend basic_bigint<Allocator> operator<<( basic_bigint<Allocator> u, unsigned k )
    {
        return u <<= k;
    }

    friend basic_bigint<Allocator> operator<<( basic_bigint<Allocator> u, int k )
    {
        return u <<= k;
    }

    friend basic_bigint<Allocator> operator>>( basic_bigint<Allocator> u, unsigned k )
    {
        return u >>= k;
    }

    friend basic_bigint<Allocator> operator>>( basic_bigint<Allocator> u, int k )
    {
        return u >>= k;
    }

    friend basic_bigint<Allocator> operator|( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x |= y;
    }

    friend basic_bigint<Allocator> operator|( basic_bigint<Allocator> x, int y )
    {
        return x |= y;
    }

    friend basic_bigint<Allocator> operator|( basic_bigint<Allocator> x, unsigned y )
    {
        return x |= y;
    }

    friend basic_bigint<Allocator> operator^( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x ^= y;
    }

    friend basic_bigint<Allocator> operator^( basic_bigint<Allocator> x, int y )
    {
        return x ^= y;
    }

    friend basic_bigint<Allocator> operator^( basic_bigint<Allocator> x, unsigned y )
    {
        return x ^= y;
    }

    friend basic_bigint<Allocator> operator&( basic_bigint<Allocator> x, const basic_bigint& y )
    {
        return x &= y;
    }

    friend basic_bigint<Allocator> operator&( basic_bigint<Allocator> x, int y )
    {
        return x &= y;
    }

    friend basic_bigint<Allocator> operator&( basic_bigint<Allocator> x, unsigned y )
    {
        return x &= y;
    }

    template <typename CharT>
    friend std::basic_ostream<CharT>& operator<<(std::basic_ostream<CharT>& os, const basic_bigint& v)
    {
        std::basic_string<CharT> s;
        v.append_to_string(s); 
        os << s;

        return os;
    }

    int compare( const basic_bigint& y ) const noexcept
    {
        const size_type y_size = y.size();
        if ( size_ == 0 && y_size == 0 )
            return 0;
        if ( is_negative() != y.is_negative())
            return y.is_negative() - is_negative();
        int code = 0;
        if ( size_ < y_size)
            code = -1;
        else if ( size_ > y_size)
            code = +1;
        else
        {
            for (size_type i = size_; i-- > 0; )
            {
                if ((*this)[i] > y[i])
                {
                    code = 1;
                    break;
                }
                else if ((*this)[i] < y[i])
                {
                    code = -1;
                    break;
                }
            }
        }
        return is_negative() ? -code : code;
    }

    uint128 trailing_zero_bits() const
    {
        // Assumes words contains the absolute magnitude,
        // even when BigInt is negative.

        for (size_t i = 0; i < size_; ++i) {
            const uint64_t w = (*this)[i];

            if (w != 0) {
                return static_cast<uint128>(i) * 64
                     + jsoncons::countr_zero(w);
            }
        }

        // Zero has no finite number of trailing zero bits.
        return (jsoncons::ext_traits::integer_limits<uint128>::max)();
    }

    uint128 bit_width() const
    {
        size_type len = size_;
        if (len == 0)
        {
            return 0;
        }
        uint128 n = 0;
        size_type mag_bit_width = ((len - 1) << 6) + static_cast<size_type>(64 - jsoncons::countl_zero((*this)[len-1]));
        if (is_negative())
        {
            bool pow2 =  jsoncons::bit_width((*this)[len-1]) == 1;
            for (std::size_t i=len; i-- > 1 && pow2; )
            {
                pow2 = ((*this)[i] == 0);
            }

            n = (pow2 ? mag_bit_width - 1 : mag_bit_width);
        }
        else
        {
            n = mag_bit_width;
        }

        return n;
    }

    int compare_abs(const basic_bigint& y) const noexcept
    {
        const size_type y_size = y.size();
        if ( size_ == 0 && y_size == 0 )
            return 0;
        int code = 0;
        if ( size_ < y_size)
            code = -1;
        else if ( size_ > y_size)
            code = 1;
        else
        {
            for (size_type i = size_; i-- > 0; )
            {
                if ((*this)[i] > y[i])
                {
                    code = 1;
                    break;
                }
                else if ((*this)[i] < y[i])
                {
                    code = -1;
                    break;
                }
            }
        }
        return code;
    }

    void divide(const basic_bigint& denom_, basic_bigint& quot, basic_bigint& rem, bool remDesired ) const
    {
        basic_bigint<Allocator> denom(denom_, get_allocator());

        if (denom.size() == 0)
        {
            JSONCONS_THROW(std::runtime_error( "Zero divide." ));
        }
        bool quot_neg = is_negative() ^ denom.is_negative();
        bool rem_neg = is_negative();
        basic_bigint<Allocator> num(*this, get_allocator());
        num.set_negative(false);
        denom.set_negative(false);
        if ( num < denom )
        {
            quot = word_type(0);
            quot.set_negative(quot_neg);
            rem = num;
            rem.set_negative(rem_neg);
            return;
        }

        if ( denom.size() == 1 && num.size() == 1 )
        {
            quot = word_type( num[0]/denom[0] );
            rem = word_type( num[0]%denom[0] );
            quot.set_negative(quot_neg);
            rem.set_negative(rem_neg);
            return;
        }
        if (denom.size() == 1 && (denom[0] & l_mask) == 0 )
        {
            // Denominator fits into a half word
            word_type divisor = denom[0], dHi = 0, q1, r, q2, dividend;
            quot.resize(size_);
            for (size_type i=size_; i-- > 0; )
            {
                dividend = (dHi << word_half_bits) | ((*this)[i] >> word_half_bits);
                q1 = dividend/divisor;
                r = dividend % divisor;
                dividend = (r << word_half_bits) | ((*this)[i] & r_mask);
                q2 = dividend/divisor;
                dHi = dividend % divisor;
                quot[i] = (q1 << word_half_bits) | q2;
            }
            quot.reduce();
            rem = dHi;
            quot.set_negative(quot_neg);
            rem.set_negative(rem_neg);
            return;
        }
        basic_bigint<Allocator> num0(num, get_allocator());
        basic_bigint<Allocator> denom0(denom, get_allocator());
        int x = 0;
        bool second_done = normalize(denom, num, x);

        size_type l = denom.size() - 1;
        size_type n = num.size() - 1;
        quot.resize(n - l);
        for (size_type i = quot.size(); i-- > 0; )
        {
            quot[i] = 0;
        }
        rem = num;
        if ( rem[n] >= denom[l] )
        {
            rem.resize(rem.size() + 1);
            n++;
            quot.resize(quot.size() + 1);
        }
        word_type d = denom[l];

        for ( size_type k = n; k > l; k-- )
        {
            // If the leading words are equal, the quotient of the leading words does not fit in a word
            word_type q = rem[k] < d ? DDquotient(rem[k], rem[k-1], d) : max_word;
            subtractmul( rem.data_ + (k - l - 1), denom.data_, l + 1, q );
            quot[k - l - 1] = q;
        }
        quot.reduce();
        quot.set_negative(quot_neg);
        if (remDesired)
        {
            unnormalize(rem, x, second_done);
            rem.set_negative(rem_neg);
        }
    }

private:
    void DDproduct( word_type A, word_type B,
                    word_type& hi, word_type& lo ) const
    // Multiplying two digits: (hi, lo) = A * B
    {
        word_type hiA = A >> word_half_bits, loA = A & r_mask,
                   hiB = B >> word_half_bits, loB = B & r_mask;

        lo = loA * loB;
        hi = hiA * hiB;
        word_type mid1 = loA * hiB;
        word_type mid2 = hiA * loB;
        word_type old = lo;
        lo += mid1 << word_half_bits;
            hi += (lo < old) + (mid1 >> word_half_bits);
        old = lo;
        lo += mid2 << word_half_bits;
            hi += (lo < old) + (mid2 >> word_half_bits);
    }

    word_type DDquotient( word_type A, word_type B, word_type d ) const
    // Divide double word (A, B) by d. Quotient = (qHi, qLo)
    {
        word_type left, middle, right, qHi, qLo, x, dLo1,
                   dHi = d >> word_half_bits, dLo = d & r_mask;
        qHi = A/(dHi + 1);
        // This initial guess of qHi may be too small.
        middle = qHi * dLo;
        left = qHi * dHi;
        x = B - (middle << word_half_bits);
        A -= (middle >> word_half_bits) + left + (x > B);
        B = x;
        dLo1 = dLo << word_half_bits;
        // Increase qHi if necessary:
        while ( A > dHi || (A == dHi && B >= dLo1) )
        {
            x = B - dLo1;
            A -= dHi + (x > B);
            B = x;
            qHi++;
        }
        qLo = ((A << word_half_bits) | (B >> word_half_bits))/(dHi + 1);
        // This initial guess of qLo may be too small.
        right = qLo * dLo;
        middle = qLo * dHi;
        x = B - right;
        A -= (x > B);
        B = x;
        x = B - (middle << word_half_bits);
            A -= (middle >> word_half_bits) + (x > B);
        B = x;
        // Increase qLo if necessary:
        while ( A || B >= d )
        {
            x = B - d;
            A -= (x > B);
            B = x;
            qLo++;
        }
        return (qHi << word_half_bits) + qLo;
    }

    void subtractmul( word_type* a, word_type* b, size_type n, word_type& q ) const
    // a -= q * b: b in n positions; correct q if necessary
    {
        word_type hi, lo, d, carry = 0;
        size_type i;
        for ( i = 0; i < n; i++ )
        {
            DDproduct( b[i], q, hi, lo );
            d = a[i];
            a[i] -= lo;
            if ( a[i] > d )
                carry++;
            d = a[i + 1];
            a[i + 1] -= hi + carry;
            carry = a[i + 1] > d;
        }
        if ( carry ) // q was too large
        {
            q--;
            carry = 0;
            for ( i = 0; i < n; i++ )
            {
                d = a[i] + carry;
                carry = d < carry;
                a[i] = d + b[i];
                if ( a[i] < d )
                    carry = 1;
            }
            a[n] = 0;
        }
    }

    bool normalize(basic_bigint& denom, basic_bigint& num, int& x) const
    {
        if (denom.size() == 0)
        {
            return false;
        }
        size_type r = denom.size() - 1;
        word_type y = denom[r];

        x = 0;
        while ( (y & l_bit) == 0 )
        {
            y <<= 1;
            x++;
        }
        denom <<= x;
        num <<= x;

        if ( r > 0 && denom[r] < denom[r-1] )
        {
            denom *= max_word;
            num *= max_word;
            return true;
        }
        return false;
    }

    void unnormalize(basic_bigint& rem, int x, bool secondDone) const
    {
        rem.reduce(); // division requires an operand without leading zero words
        if (secondDone)
        {
            rem /= max_word;
        }
        if ( x > 0 )
        {
            rem >>= x;
        }
    }
 
    static word_type next_power_of_two(word_type n) {
        n = n - 1;
        n |= n >> 1u;
        n |= n >> 2u;
        n |= n >> 4u;
        n |= n >> 8u;
        n |= n >> 16u;
        n |= n >> 32u;
        return n + 1;
    }
public:
    template <typename CharT>
    friend to_bignum_result<CharT> to_bigint(const CharT* s, basic_bigint& val, int radix)
    {
        return to_bigint(s, std::char_traits<CharT>::length(s), val, radix);
    }

    template <typename CharT>
    friend to_bignum_result<CharT> to_bigint(const CharT* s, size_type length, basic_bigint& val, int radix)
    {
        if (!(radix >= 2 && radix <= 16))
        {
            JSONCONS_THROW(std::runtime_error("Unsupported radix"));
        }

        const CharT* cur = s;
        const CharT* last = s + length;

        bool neg;
        if (*cur == '-')
        {
            neg = true;
            cur++;
        }
        else
        {
            neg = false;
        }

        while (cur < last)
        {
            CharT c = *cur;
            word_type d;
            switch (c)
            {
                case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                    d = (word_type)(c - '0');
                    break;
                case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    d = (word_type)(c - ('a' - 10u));
                    break;
                case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                    d = (word_type)(c - ('A' - 10u));
                    break;
                default:
                    return to_bignum_result<CharT>(cur, bignum_errc::invalid_argument);
            }
            if ((int)d >= radix)
            {
                return to_bignum_result<CharT>(cur, bignum_errc::invalid_argument);
            }
            val *= radix;
            val += d;
            ++cur;
        }

        if ( neg )
        {
            val.set_negative(true);
        }
        return to_bignum_result<CharT>(cur, bignum_errc{});
    }

    template <typename CharT, typename BAlloc>
    friend void append_to_string(const basic_bigint& value, std::basic_string<CharT, std::char_traits<CharT>, BAlloc>& buf)
    {
        if (value.is_zero())
        {
            buf.push_back('0');
            return;
        }
        if (value.is_negative())
        {
            buf.push_back('-');
        }

        size_type start = buf.size();
        basic_bigint v(value);

        size_type len = (v.size() * word_bits / 3) + 2;
        buf.reserve(start+len);

        word_type r;
        basic_bigint R(value.get_allocator());
        basic_bigint LP10(max_unsigned_power_10, value.get_allocator());

        do
        {
            v.divide(LP10, v, R, true);

            r = (R.size() ? R[0] : 0);
            for (size_type j = 0; j < imax_unsigned_power_10; j++)
            {
                buf.push_back(CharT(r % 10u + '0'));
                r /= 10u;
                if (r + v.size() == 0)
                    break;
            }
        } while (v.size() > 0);

        std::reverse(buf.begin()+start, buf.end());
        
    }

    bool is_zero() const {
        return size() == 0;
    }

    bool test_bit(uint64_t bitIndex) const noexcept
    {
        const uint64_t wordIndex = bitIndex / 64;
        const unsigned bit = static_cast<unsigned>(bitIndex % 64);

        if (wordIndex >= size_)
            return false;

        return (((*this)[static_cast<size_t>(wordIndex)] >> bit) & 1ULL) != 0;
    }

    bool any_low_bits(uint64_t count) const noexcept
    {
        // Check whether any of bits [0, count) are set.
        if (size_ == 0)
            return false;

        const uint64_t wholeWords = count / 64;
        const unsigned remainingBits = static_cast<unsigned>(count % 64);

        // Check complete 64-bit limbs.
        const size_t limit =
            wholeWords >= size_
                ? size_
                : static_cast<size_t>(wholeWords);

        for (size_t i = 0; i < limit; ++i) {
            if ((*this)[i] != 0)
                return true;
        }

        // Check remaining low bits of the next limb.
        if (remainingBits != 0 && wholeWords < size_) {
            const uint64_t mask = (1ULL << remainingBits) - 1;

            if (((*this)[static_cast<size_t>(wholeWords)] & mask) != 0)
                return true;
        }

        return false;
    }

    uint64_t bit_length() const noexcept
    {
        // Assumes words stores the absolute magnitude,
        // even when BigInt is negative.

        for (size_t i = size_; i-- > 0;) {
            const uint64_t w = (*this)[i];

            if (w != 0) {
                return static_cast<uint64_t>(i) * 64
                     + 64 - jsoncons::countl_zero(w);
            }
        }

        return 0;
    }

    uint64_t divmod_small(uint64_t divisor)
    {
        if (divisor == 0)
        {
            JSONCONS_THROW(std::runtime_error( "Divide by zero." ));
        }

        uint64_t remainder = 0;

        for (size_t i = size_; i-- > 0;) {
            const uint128 current =
                (static_cast<uint128>(remainder) << 64) | (*this)[i];

            const uint64_t q =
                static_cast<uint64_t>(current / divisor);

            (*this)[i] = q;

            remainder = static_cast<uint64_t>(
                current - static_cast<uint128>(q) * divisor
            );
        }

        normalize();
        return remainder;
    }

    uint64_t mod_small(uint64_t divisor) const
    {
        if (divisor == 0)
            JSONCONS_THROW(std::runtime_error( "Divide by zero." ));

        uint64_t remainder = 0;

        for (size_t i = size_; i-- > 0;) {
            const uint128 current =
                (static_cast<uint128>(remainder) << 64) | (*this)[i];

            remainder = static_cast<uint64_t>(current % divisor);
        }

        return remainder;
    }

    void normalize()
    {
        while (!empty() && back() == 0)
            resize(size_ - 1);

        if (empty())
            set_negative(false);
    }

    size_type size() const noexcept
    {
        return size_;
    }

    word_type* data()
    {
        return data_;
    }

    const word_type* data() const
    {
        return data_;
    }

    bool is_allocated() const noexcept
    {
        return data_ != local_;
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    word_type back() const noexcept
    {
        return data_[size_ - 1];
    }

    word_type& back() noexcept
    {
        return data_[size_ - 1];
    }

    word_type operator[](size_type i) const noexcept
    {
        return data_[i];
    }

    word_type& operator[](size_type i) noexcept
    {
        return data_[i];
    }

    void resize(size_type n)
    {
        reserve(n);

        for (size_type i = size_; i < n; ++i)
        {
            data_[i] = 0;
        }

        size_ = n;
    }

    void reserve(size_type n)
    {
        if (n <= capacity_)
        {
            return;
        }

        const size_type max_capacity =
            allocator_traits_type::max_size(this->allocator());

        if (n > max_capacity)
        {
            JSONCONS_THROW(
                std::length_error("bigint capacity exceeded"));
        }

        const size_type capacity_new = (std::max)(
            n,
            capacity_ > max_capacity / 2
                ? max_capacity
                : capacity_ * 2);

        word_type* data_new =
            allocator_traits_type::allocate(
                this->allocator(), capacity_new);

        for (size_type i = 0; i < size_; ++i)
        {
            ::new (static_cast<void*>(data_new + i))
                word_type(data_[i]);
        }

        for (size_type i = size_; i < capacity_new; ++i)
        {
            ::new (static_cast<void*>(data_new + i))
                word_type;
        }

        if (is_allocated())
        {
            allocator_traits_type::deallocate(
                this->allocator(), data_, capacity_);
        }

        data_ = data_new;
        capacity_ = capacity_new;
    }

    void reduce() noexcept
    {
        while (!empty() && back() == 0)
        {
            --size_;
        }

        if (empty())
        {
            is_negative_ = false;
        }
    }
private:

    void destroy() noexcept
    {
        if (is_allocated())
        {
            allocator_traits_type::deallocate(
                this->allocator(), data_, capacity_);
        }

        data_ = local_;
        capacity_ = 2;
        size_ = 0;
        is_negative_ = false;
    }

    void copy_from(const basic_bigint& other)
    {
        resize(other.size_);

        std::copy_n(other.data_, other.size_, data_);

        is_negative_ = other.is_negative_;
    }

    void move_from(basic_bigint& other) noexcept
    {
        if (other.is_allocated())
        {
            data_ = other.data_;
            capacity_ = other.capacity_;

            other.data_ = other.local_;
            other.capacity_ = 2;
        }
        else
        {
            std::memcpy(local_, other.local_, sizeof(local_));
        }

        size_ = other.size_;
        is_negative_ = other.is_negative_;

        other.size_ = 0;
        other.is_negative_ = false;
    }

    void steal_from(basic_bigint& other) noexcept
    {
        if (other.is_allocated())
        {
            data_ = other.data_;
            capacity_ = other.capacity_;

            other.data_ = other.local_;
            other.capacity_ = 2;
        }
        else
        {
            std::memcpy(local_, other.local_, sizeof(local_));
        }

        size_ = other.size_;
        is_negative_ = other.is_negative_;

        other.size_ = 0;
        other.is_negative_ = false;
    }

    void swap_storage(basic_bigint& other) noexcept
    {
        using std::swap;

        if (is_allocated())
        {
            if (other.is_allocated())
            {
                swap(data_, other.data_);
            }
            else
            {
                std::memcpy(local_, other.local_, sizeof(local_));

                other.data_ = data_;
                data_ = local_;
            }
        }
        else
        {
            if (other.is_allocated())
            {
                std::memcpy(other.local_, local_, sizeof(local_));

                data_ = other.data_;
                other.data_ = other.local_;
            }
            else
            {
                word_type temp[2];

                std::memcpy(temp, local_, sizeof(local_));
                std::memcpy(local_, other.local_, sizeof(local_));
                std::memcpy(other.local_, temp, sizeof(local_));
            }
        }

        swap(size_, other.size_);
        swap(capacity_, other.capacity_);
        swap(is_negative_, other.is_negative_);
    }

    void add_magnitude(word_type y)
    {
        dword_type carry = y;
        size_type i = 0;

        while (i < size_ && carry != 0)
        {
            dword_type x = dword_type(data_[i]) + carry;
            data_[i] = static_cast<word_type>(x);
            carry = x >> 64;
            ++i;
        }

        if (carry != 0)
        {
            resize(size_ + 1);
            back() = static_cast<word_type>(carry);
        }
    }
};

template <typename Allocator>
basic_bigint<Allocator> absb( const basic_bigint<Allocator>& a )
{
    if ( a.is_negative())
    {
        return -a;
    }
    return a;
}

template <typename Allocator>
basic_bigint<Allocator> powb(basic_bigint<Allocator> base, std::size_t n)
{
    basic_bigint<Allocator> result{1};

    while ( n )
    {
        if ( n & 1 )
        {
            result *= base;
        }
        n >>= 1;

        if (n)
        {
            base *= base;
        }
    }

    return result;
}

template <typename Allocator>
basic_bigint<Allocator> sqrtb(const basic_bigint<Allocator>& a)
{
    basic_bigint<Allocator> x = a;
    basic_bigint<Allocator> b = a;
    basic_bigint<Allocator> q;

    b <<= 1;
    while ( (void)(b >>= 2), b > 0 )
    {
        x >>= 1;
    }
    while ( x > (q = a/x) + 1 || x < q - 1 )
    {
        x += q;
        x >>= 1;
    }
    return x < q ? x : q;
}

namespace detail {

template <typename CharT, typename Allocator>
to_bignum_result<CharT> to_bigint(const CharT* data, std::size_t length,
    bool neg, basic_bigint<Allocator>& value, const Allocator& alloc)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_bignum_result<CharT>(data, bignum_errc::invalid_argument);
    }

    using word_type = typename basic_bigint<Allocator>::word_type;

    const CharT* last = data + length;
    const CharT* p = data;

    while (p < last && *p == '0')
    {
        ++p;
    }
    if (p == last)
    {
        value = std::move(basic_bigint<Allocator>{0, alloc});
        return to_bignum_result<CharT>(last, bignum_errc{});
    }
    std::size_t num_digits = last - data;
    std::size_t num_words;
    if (length < 10)
    {
        num_words = 1;
    }
    else
    {
        std::size_t num_bits = (std::size_t)(((num_digits * detail::bits_per_digit[10]) >> 10) + 1);
        num_words = (num_bits + 63) >> 6;
    }

    basic_bigint<Allocator> v(0, alloc);
    v.reserve(num_words);
    for (std::size_t i = 0; i < length; i++)
    {
        CharT c = data[i];
        if (JSONCONS_LIKELY(c >= '0' && c <= '9'))
        {
            v *= 10u;
            /*std::cout << "After multiply: "
          << "i=" << i
          << ", size=" << v.size()
          << "\n";*/
            word_type d = static_cast<word_type>(c - '0');
            if (d != 0)
            {
                v += d;
 /*std::cout << "After add: "
              << "i=" << i
              << ", size=" << v.size()
              << "\n";*/            
            }
        }
        else
        {
            return to_bignum_result<CharT>(data + i, bignum_errc::invalid_argument);
        }
    }

    if (neg)
    {
        v.set_negative(true);
    }

    value = std::move(v);
    return to_bignum_result<CharT>(last, bignum_errc{});
}

} // namespace detail

template <typename CharT, typename Allocator>
to_bignum_result<CharT> to_bigint(const CharT* data, std::size_t length,
    basic_bigint<Allocator>& value, const Allocator& alloc)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_bignum_result<CharT>(data, bignum_errc::invalid_argument);
    }

    if (*data == '-')
    {
        return jsoncons::detail::to_bigint(data + 1, length - 1, true, value, alloc);
    }
    else
    {
        return jsoncons::detail::to_bigint(data, length, false, value, alloc);
    }
}

template <typename CharT>
to_bignum_result<CharT> to_bigint(const CharT* s, basic_bigint<std::allocator<uint64_t>>& value)
{
    return to_bigint(s, std::char_traits<CharT>::length(s), value);
}

template <typename CharT>
to_bignum_result<CharT> to_bigint(const CharT* data, std::size_t length,
    basic_bigint<std::allocator<uint64_t>>& value)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_bignum_result<CharT>(data, bignum_errc::invalid_argument);
    }

    if (*data == '-')
    {
        return jsoncons::detail::to_bigint(data+1, length-1, true, value, std::allocator<uint64_t>{}); 
    }
    else
    {
        return jsoncons::detail::to_bigint(data, length, false, value, std::allocator<uint64_t>{}); 
    }
}

template <typename Allocator>
std::string to_string(const basic_bigint<Allocator>& value)
{
    return value.to_string();
}

using bigint = basic_bigint<std::allocator<uint64_t>>;

} // namespace jsoncons

#endif // JSONCONS_UTILITY_BIGINT_HPP
