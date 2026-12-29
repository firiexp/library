#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_POWK_ALL_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_POWK_ALL_CPP

#include "modint_base.cpp"

#ifndef FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
using mint = modint<MOD>;
#define FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
#endif

namespace powk_all_detail {
inline void build(vector<mint> &res, int n, ll k) {
    assert(n >= 0 && k >= 0 && size_t(n) < res.size());
    unsigned last = n;
    if (k <= 2) {
        if (!k) fill(res.begin() + 1, res.begin() + (last + 1), mint(1));
        else for (unsigned i = 1; i <= last; ++i) res[i] = k == 1 ? mint(i) : mint(i) * mint(i);
        return;
    }
    if (!n) return;
    res[1] = 1;
    if (n == 1) return;
    res[2] = mint(2).pow(k);
    vector<unsigned short> factor(n / 2 + 1);
    vector<unsigned> primes;
    constexpr unsigned block = 512;
    constexpr int width = 8;
    unsigned batch[block];
    for (unsigned lo = 3; lo <= last; ) {
        unsigned hi = min(last + 1, lo + 2 * min(lo, block));
        int count = 0;
        for (unsigned i = lo; i < hi; i += 2) {
            batch[count] = i;
            count += !factor[i / 2];
        }
        int j = 0;
        for (; j + width <= count; j += width) {
            mint x[width], r[width];
            for (int h = 0; h < width; ++h) {
                x[h] = batch[j + h];
                r[h] = 1;
            }
            for (ll e = k; e; e >>= 1) {
                if (e & 1) for (int h = 0; h < width; ++h) r[h] *= x[h];
                for (auto &a : x) a *= a;
            }
            for (int h = 0; h < width; ++h) res[batch[j + h]] = r[h];
        }
        for (; j < count; ++j) res[batch[j]] = mint(batch[j]).pow(k);
        for (unsigned i = lo; i < hi && i <= last / 3; i += 2) {
            unsigned limit = factor[i / 2];
            if (!limit && 1ULL * i * i <= last) primes.push_back(i);
            for (unsigned p : primes) {
                auto v = 1ULL * i * p;
                if (v > last) break;
                res[v] = res[i] * res[p];
                factor[v / 2] = p;
                if (p == limit) break;
            }
        }
        lo = hi;
    }
    for (int i = 2; i <= n / 2; ++i) res[i * 2] = res[i] * res[2];
}
}

inline vector<mint> powk_all(int n, ll k) {
    assert(n >= 0 && k >= 0);
    vector<mint> res(size_t(n) + 1);
    powk_all_detail::build(res, n, k);
    return res;
}

#endif

/**
 * @brief k乗テーブル(1からnまでのi^k)
 */
