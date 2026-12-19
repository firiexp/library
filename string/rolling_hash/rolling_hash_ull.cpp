#ifndef FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_ULL_CPP
#define FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_ULL_CPP

#include "rolling_hash_common.cpp"

namespace rolling_hash_detail {
struct MersenneArithmetic {
    using Value = unsigned long long;
    static constexpr Value mod = (1ULL << 61) - 1;

    static Value base() {
        Value z = (chrono::system_clock::now().time_since_epoch().count() & 0xffffffffULL) + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z % (mod - 2) + 2;
    }

    static Value reduce(Value x) {
        x = (x & mod) + (x >> 61);
        return x >= mod ? x - mod : x;
    }

    static Value product(Value x, Value y) {
        __uint128_t z = (__uint128_t)x * y;
        return (Value(z) & mod) + Value(z >> 61);
    }

    static Value append(Value a, Value b, Value c) {
        return reduce(product(a, b) + c);
    }

    static Value subtract(Value a, Value b, Value power) {
        return reduce(a + 2 * mod - product(b, power));
    }
};
}

using RollingHashUll = rolling_hash_detail::BasicRollingHash<rolling_hash_detail::MersenneArithmetic>;

/**
 * @brief ローリングハッシュ（mod 2^61-1）
 */

#endif
