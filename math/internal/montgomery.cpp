#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_MONTGOMERY_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_MONTGOMERY_CPP

namespace modular_detail {
using U64 = unsigned long long;

inline U64 high(U64 a, U64 b) {
#ifdef __SIZEOF_INT128__
    return (static_cast<unsigned __int128>(a) * b) >> 64;
#else
    U64 x = unsigned(a), y = unsigned(b);
    U64 s = (a >> 32) * y + (x * y >> 32);
    U64 t = x * (b >> 32) + unsigned(s);
    return (a >> 32) * (b >> 32) + (s >> 32) + (t >> 32);
#endif
}

template<class U, bool lazy = false>
struct Montgomery {
    static_assert(std::is_same_v<U, unsigned> || std::is_same_v<U, U64>);
    U mod, inv, one, r2;

    explicit Montgomery(U m) : mod(m), inv(m) {
        assert(m > 1 && (m & 1));
        if constexpr (lazy) assert(m <= U(-1) / 4);
        for (int i = 3; i < int(sizeof(U) * 8); i *= 2) inv *= 2 - m * inv;
        one = -m % m;
        if constexpr (sizeof(U) == 4) {
            r2 = U64(one) * one % m;
        } else {
            r2 = one;
            for (int i = 0; i < 4; ++i) r2 = r2 >= m - r2 ? r2 - (m - r2) : r2 + r2;
            for (int i = 0; i < 4; ++i) r2 = mul(r2, r2);
            if (r2 >= m) r2 -= m;
        }
    }

    static U upper(U a, U b) {
        if constexpr (sizeof(U) == 4) return U64(a) * b >> 32;
        else return high(a, b);
    }

    U mul(U a, U b) const {
        U x = upper(a, b), y = upper(a * b * inv, mod);
        if constexpr (lazy) return x + mod - y;
        else return x < y ? x - y + mod : x - y;
    }

    U encode(U x) const { return mul(x, r2); }
    U normalize(U x) const { return lazy && x >= mod ? x - mod : x; }
    U decode(U x) const { return normalize(mul(x, 1)); }
    bool is_one(U x) const { return x == one || (lazy && x == one + mod); }

    U power(U x, U64 n) const {
        U y = one;
        while (n) {
            if (n & 1) y = mul(y, x);
            x = mul(x, x);
            n >>= 1;
        }
        return y;
    }
};
}

#endif

/**
 * @brief 奇数 mod の Montgomery 乗算
 */
