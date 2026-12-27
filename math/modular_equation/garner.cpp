#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_GARNER_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_GARNER_CPP

#include "../modular/modinv.cpp"

namespace garner_detail {
using U64 = unsigned long long;

inline ll normalize(ll x, ll m) {
    if (x < 0 || x >= m) {
        x %= m;
        if (x < 0) x += m;
    }
    return x;
}

inline U64 reduce(U64 a, U64 b, U64 c, U64 m) {
    assert(a < m);
#ifdef __SIZEOF_INT128__
    auto v = static_cast<unsigned __int128>(a) * b + c;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(FIRIEXP_DISABLE_ASM)
    U64 lo = v, hi = v >> 64;
    __asm__ volatile ("div{q} %2" : "+a"(lo), "+d"(hi) : "r"(m) : "cc");
    return hi;
#else
    return v % m;
#endif
#else
    if ((a | b | c) <= ~0U) return (a * b + c) % m;
    c %= m;
    while (b) {
        if (b & 1) {
            c += a;
            if (c >= m) c -= m;
        }
        a += a;
        if (a >= m) a -= m;
        b >>= 1;
    }
    return c;
#endif
}

inline ll digit(ll r, ll m, ll p, ll s) {
    ll diff = normalize(r, m) - s;
    if (diff < 0) diff += m;
    return reduce(diff, mod_inv(p, m), 0, m);
}

inline ll few(const vector<pair<ll, ll>> &a, ll mod) {
    ll m = a[0].second, n = a[1].second;
    ll d = normalize(a[0].first, m);
    ll e = digit(a[1].first, n, m, d < n ? d : d % n);
    ll x;
    if (a.size() == 3) {
        ll k = a[2].second, p = m < k ? m : m % k;
        ll f = digit(a[2].first, k, reduce(p, n, 0, k), reduce(p, e, d, k));
        x = reduce(f % mod, n, e, mod);
    } else {
        x = e % mod;
    }
    return reduce(x, m, d, mod);
}

template<bool small>
inline ll solve(const vector<pair<ll, ll>> &a, ll mod) {
    struct Narrow { unsigned p = 1, s = 0; U64 inv = 0; };
    struct Wide { U64 p = 1, s = 0; };
    using Row = std::conditional_t<small, Narrow, Wide>;
    size_t n = a.size();
    vector<Row> data(n);
    if constexpr (small) {
        for (size_t j = 0; j < n; ++j) data[j].inv = ~0ULL / a[j].second + 1;
    }
    ll x = 0, prod = 1;
    for (size_t i = 0; i < n; ++i) {
        ll m = a[i].second;
        if (m == 1) continue;
        ll d = digit(a[i].first, m, data[i].p, data[i].s);
        x = reduce(prod, d, x, mod);
        if (i + 1 == n) break;
        prod = reduce(prod, m, 0, mod);
        for (size_t j = i + 1; j < n; ++j) {
            U64 k = a[j].second;
            if (k == 1) continue;
            auto &t = data[j];
            if constexpr (small) {
                auto rem = [=](U64 z) {
#ifdef __SIZEOF_INT128__
                    U64 q = (static_cast<unsigned __int128>(z) * t.inv) >> 64;
                    U64 v = q * k;
                    return z < v ? z - v + k : z - v;
#else
                    return z % k;
#endif
                };
                t.s = rem(U64(t.p) * d + t.s);
                t.p = rem(U64(t.p) * m);
            } else {
                t.s = reduce(t.p, d, t.s, k);
                t.p = reduce(t.p, m, 0, k);
            }
        }
    }
    return x;
}
}

inline ll Garner(const vector<pair<ll, ll>> &equations, ll mod) {
    assert(mod > 0);
#ifndef NDEBUG
    for (size_t i = 0; i < equations.size(); ++i) {
        ll m = equations[i].second;
        assert(m > 0);
        for (size_t j = 0; j < i; ++j) assert(std::gcd(m, equations[j].second) == 1);
    }
#endif
    if (mod == 1 || equations.empty()) return 0;
    if (equations.size() == 1) {
        return garner_detail::normalize(equations[0].first, equations[0].second) % mod;
    }
    bool small = true;
    for (auto [r, m] : equations) {
        if (mod == m) return garner_detail::normalize(r, m);
        if (m > ~0U) small = false;
    }
    if (equations.size() <= 3) return garner_detail::few(equations, mod);
    if (small) return garner_detail::solve<true>(equations, mod);
    return garner_detail::solve<false>(equations, mod);
}

#endif

/**
 * @brief Garnerのアルゴリズム
 */
