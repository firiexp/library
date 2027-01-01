#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_BIGINTEGER_SHIFT_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_BIGINTEGER_SHIFT_CPP

#include "biginteger.cpp"

namespace BigIntegerDetail {
template<int IO_BASE>
struct Shift {
    using Self = BasicBigInteger<IO_BASE>;
    using Ops = Magnitude<IO_BASE>;
    using Digits = typename Ops::Digits;

    static Digits power_of_two(int bits) {
        Digits result{1}, factor{2};
        while (bits) {
            if (bits & 1) result = Ops::multiply(result, factor);
            bits >>= 1;
            if (bits) factor = Ops::multiply(factor, factor);
        }
        return result;
    }

    static Self &left(Self &a, int bits) {
        assert(bits >= 0);
        if (a.is_zero() || bits == 0) return a;
        auto &digits = a.digits;
        if constexpr (IO_BASE == 16) {
            Ops::multiply_small(digits, 1u << (bits % 32));
            digits.insert(digits.begin(), bits / 32, 0);
        } else if (bits < 32) Ops::multiply_small(digits, 1u << bits);
        else digits = Ops::multiply(digits, power_of_two(bits));
        return a;
    }

    static Self &right(Self &a, int bits) {
        assert(bits >= 0);
        if (a.is_zero() || bits == 0) return a;
        auto &digits = a.digits;
        bool discarded = false;
        if constexpr (IO_BASE == 16) {
            size_t drop = min(digits.size(), size_t(bits / 32));
            for (size_t i = 0; i < drop; ++i) discarded |= digits[i] != 0;
            digits.erase(digits.begin(), digits.begin() + drop);
            int shift = bits % 32;
            if (shift) {
                u32 carry = 0, mask = (1u << shift) - 1;
                for (size_t i = digits.size(); i-- > 0;) {
                    u32 next = digits[i] & mask;
                    digits[i] = (digits[i] >> shift) | (carry << (32 - shift));
                    carry = next;
                }
                discarded |= carry != 0;
            }
            Ops::trim(digits);
        } else if (bits < 32) discarded = Ops::divide_small(digits, 1u << bits) != 0;
        else if (u64(bits) >= 27ULL * digits.size()) { digits.clear(); discarded = true; }
        else {
            auto result = Ops::divide(digits, power_of_two(bits));
            digits = std::move(result.first);
            discarded = !result.second.empty();
        }
        if (a.negative && discarded) Ops::increment(digits);
        if (digits.empty()) a.negative = false;
        return a;
    }
};
}

template<int IO_BASE>
inline BasicBigInteger<IO_BASE> &operator<<=(BasicBigInteger<IO_BASE> &a, int bits) {
    return BigIntegerDetail::Shift<IO_BASE>::left(a, bits);
}

template<int IO_BASE>
inline BasicBigInteger<IO_BASE> &operator>>=(BasicBigInteger<IO_BASE> &a, int bits) {
    return BigIntegerDetail::Shift<IO_BASE>::right(a, bits);
}

template<int IO_BASE>
inline BasicBigInteger<IO_BASE> operator<<(BasicBigInteger<IO_BASE> a, int bits) {
    a <<= bits;
    return a;
}

template<int IO_BASE>
inline BasicBigInteger<IO_BASE> operator>>(BasicBigInteger<IO_BASE> a, int bits) {
    a >>= bits;
    return a;
}

#endif

/**
 * @brief 多倍長整数のビットシフト
 */
