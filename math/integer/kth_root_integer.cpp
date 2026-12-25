#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_KTH_ROOT_INTEGER_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_KTH_ROOT_INTEGER_CPP

inline ull kth_root_integer(ull a, ull k) {
    assert(k >= 1);
    if (k == 1 || a <= 1) return a;
    unsigned top = 63 - __builtin_clzll(a);
    if (k > top) return 1;
    constexpr int cutoff = 8;
    if (k >= cutoff) {
        static constexpr auto table = [] {
            constexpr int capacity = [] {
                int n = 0;
                for (int e = cutoff; e < 64; ++e) n += 2 << (63 / e);
                return n;
            }();
            struct Table {
                unsigned short begin[64], index[64][64];
                ull threshold[capacity];
            } t{};
            int i = 0;
            for (int e = cutoff; e < 64; ++e) {
                t.begin[e] = i;
                int bit = e;
                for (ull x = 3; ; ++x) {
                    __uint128_t p = 1;
                    for (int j = 0; j < e; ++j) p *= x;
                    while (bit < 64 && (1ULL << bit) < p) t.index[e][bit++] = i;
                    t.threshold[i++] = p >> 64 ? ~0ULL : ull(p) - 1;
                    if (p >> 64) break;
                }
            }
            return t;
        }();
        int i = table.index[k][top];
        while (table.threshold[i] < a) ++i;
        return 2 + i - table.begin[k];
    }
    ull x = k == 2 ? std::sqrt(double(a)) : std::pow(double(a), 1.0 / k);
    auto power = [&](ull y) {
        __uint128_t p = __uint128_t(y) * y;
        for (unsigned i = 2; i < k; ++i) p *= y;
        return p;
    };
    while (power(x) > a) --x;
    while (power(x + 1) <= a) ++x;
    return x;
}

#endif

/**
 * @brief 整数k乗根(K-th Root Integer)
 */
