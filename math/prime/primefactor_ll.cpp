#ifndef FIRIEXP_LIBRARY_MATH_PRIME_PRIMEFACTOR_LL_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_PRIMEFACTOR_LL_CPP

#include "exact_div.cpp"
#include "miller_rabin.cpp"

namespace miller_rabin_detail {
struct mod64 {
    using U = unsigned long long;
    inline static thread_local modular_detail::Montgomery<U> ctx{3};
    U n;
    mod64(U x = 0) : n(ctx.encode(x)) {}
    static void set_mod(U m) {
        assert(m < (1ULL << 63));
        ctx = modular_detail::Montgomery<U>(m);
    }
    mod64 &operator*=(mod64 x) {
        n = ctx.mul(n, x.n);
        return *this;
    }
    mod64 &operator+=(mod64 x) {
        n += x.n;
        if (n >= ctx.mod) n -= ctx.mod;
        return *this;
    }
    U val() const { return ctx.decode(n); }
};
}

namespace primefactor_ll_detail {

#if defined(__SIZEOF_INT128__)
using Wide = __uint128_t;
#else
using Wide = ull;
#endif

inline vector<ExactDiv<ull>> get_prime(int n){
    if(n <= 1) return vector<ExactDiv<ull>>();
    vector<bool> is_prime(n+1, true);
    vector<ExactDiv<ull>> prime;
    is_prime[0] = is_prime[1] = false;
    for (int i = 2; i <= n; ++i) {
        if(is_prime[i]) prime.emplace_back(i);
        for (auto &&j : prime){
            ull v = (ull)i * j.val;
            if(v > (ull)n) break;
            is_prime[v] = false;
            if(j.divide(i)) break;
        }
    }
    return prime;
}

inline constexpr int pollard_pm1_bound = 3000;
inline const auto &primes() {
    static const auto table = get_prime(pollard_pm1_bound);
    return table;
}

inline constexpr ull pollard_batch_size = 208;
inline constexpr ull pollard_pm1_trigger = 2048;
inline constexpr ull pollard_pm1_mod_threshold = 500000000000000000ULL;
inline constexpr ull pollard_lazy_mod_limit = 1ULL << 61;

#if defined(__SIZEOF_INT128__)
// REDC の結果を正規化しない。mod < 2^61 なら rho 内の値は 4 * mod 未満に収まる。
struct mod64_lazy {
    ull n;
    inline static thread_local ull mod, inv, r2;
    mod64_lazy() : n(0) {}
    mod64_lazy(ull x) : n(init(x)) {}
    static void set_mod(ull m) {
        mod = inv = m;
        for (int i = 0; i < 5; ++i) inv *= 2 - inv * m;
        inv = -inv;
        r2 = -Wide(m) % m;
    }
    static ull reduce(Wide x) {
        ull q = (ull)x * inv;
        return (x + Wide(q) * mod) >> 64;
    }
    static ull init(ull x) {
        ull y = reduce(Wide(x) * r2);
        return y >= mod ? y - mod : y;
    }
    mod64_lazy& operator*=(mod64_lazy x) {
        n = reduce(Wide(n) * x.n);
        return *this;
    }
    mod64_lazy& operator+=(mod64_lazy x) {
        n += x.n;
        return *this;
    }
};
#else
using mod64_lazy = miller_rabin_detail::mod64;
#endif

inline vector<ull> get_pollard_pm1_exponents() {
    vector<ull> res;
    ull product = 1;
    for (auto &&p : primes()) {
        if (p.val > pollard_pm1_bound) break;
        ull power = p.val;
        while (power <= pollard_pm1_bound / p.val) power *= p.val;
        if (product > ull(-1) / power) {
            res.emplace_back(product);
            product = 1;
        }
        product *= power;
    }
    res.emplace_back(product);
    return res;
}

inline const auto &pollard_pm1_exponents() {
    static const auto table = get_pollard_pm1_exponents();
    return table;
}

inline mod64_lazy pow_mod64_lazy(mod64_lazy x, ull exponent) {
    mod64_lazy res = x;
#if defined(__GNUC__) || defined(__clang__)
    int bit = 62 - __builtin_clzll(exponent);
#else
    int bit = -1;
    for (ull x = exponent; x > 1; x >>= 1) ++bit;
#endif
    for (; bit >= 0; --bit) {
        res *= res;
        if ((exponent >> bit) & 1) res *= x;
    }
    return res;
}

inline ull pollard_pm1(ull n) {
    mod64_lazy::set_mod(n);
    mod64_lazy x(2), one(1);
    for (ull exponent : pollard_pm1_exponents()) {
        x = pow_mod64_lazy(x, exponent);
    }
    ull diff = x.n > one.n ? x.n - one.n : one.n - x.n;
    ull g = gcd(diff, n);
    return g != 1 && g != n ? g : 0;
}

inline mt19937_64 &pollard_rng() {
    static thread_local mt19937_64 rng(0x8a5cd789635d2dffULL);
    return rng;
}

template<class Mint>
inline ull pollard_rho_impl(ull nn, bool use_pm1) {
    auto &rng = pollard_rng();
    uniform_int_distribution<ull> ra(1, nn - 1);
    Mint::set_mod(nn);
    bool pm1_done = !use_pm1;
    while(true){
        ull c_ = ra(rng), g = 1, r = 1;
        while(c_ == nn - 2) c_ = ra(rng);
        Mint y(ra(rng)), xx(0), c(c_), ys(0), q(1);
        while(g == 1){
            xx.n = y.n;
            for (ull i = 0; i < r; ++i) {
                y *= y; y += c;
            }
            ull k = 0; g = 1;
            while(k < r && g == 1){
                ull lim = min(pollard_batch_size, r - k);
                for (ull i = 0; i < lim; ++i) {
                    ys.n = y.n;
                    y *= y; y += c;
                    Mint diff;
                    diff.n = xx.n > y.n ? xx.n - y.n : y.n - xx.n;
                    q *= diff;
                }
                g = gcd<ull>(q.n, nn);
                k += pollard_batch_size;
            }
            r *= 2;
            if (!pm1_done && r == pollard_pm1_trigger) {
                ull factor = pollard_pm1(nn);
                if (factor != 0) return factor;
                pm1_done = true;
            }
        }
        if(g == nn) g = 1;
        while (g == 1){
            ys *= ys; ys += c;
            ull diff = xx.n > ys.n ? xx.n - ys.n : ys.n - xx.n;
            g = gcd<ull>(diff, nn);
        }
        if (g != nn) return g;
    }
}

}

template<class T>
inline T pollard_rho(T n) {
    assert(n >= 4 && static_cast<ull>(n) < (1ULL << 63));
    ull nn = n;
    if ((nn & 1) == 0) return 2;
    if (nn < primefactor_ll_detail::pollard_lazy_mod_limit) {
        return (T)primefactor_ll_detail::pollard_rho_impl<primefactor_ll_detail::mod64_lazy>(
            nn, nn >= primefactor_ll_detail::pollard_pm1_mod_threshold);
    }
    return (T)primefactor_ll_detail::pollard_rho_impl<miller_rabin_detail::mod64>(nn, false);
}

namespace primefactor_ll_detail {

template<class T>
inline void prime_factor_impl(T n, vector<T> &res, bool trial){
    if(trial) {
        for (auto &&i : primes()) {
            while (i.divide(n)){
                res.emplace_back(i.val);
                n /= i.val;
            }
        }
    }
    if(n == 1) return;
    if(miller_rabin(n)) {
        res.emplace_back(n);
        return;
    }
#if defined(__GNUC__) || defined(__clang__)
    ull root = __builtin_sqrtl((long double)n);
#else
    ull root = sqrt((long double)n);
#endif
    while ((Wide)(root + 1) * (root + 1) <= (ull)n) ++root;
    while ((Wide)root * root > (ull)n) --root;
    if ((Wide)root * root == (ull)n) {
        size_t first = res.size();
        prime_factor_impl((T)root, res, false);
        size_t last = res.size();
        res.reserve(last + last - first);
        for (size_t i = first; i < last; ++i) res.push_back(res[i]);
        return;
    }
    T x = pollard_rho(n);
    prime_factor_impl(x, res, false);
    prime_factor_impl(n / x, res, false);
}

}

template<class T>
inline vector<T> prime_factor(T n){
    assert(n >= 1 && static_cast<ull>(n) < (1ULL << 63));
    vector<T> res;
    primefactor_ll_detail::prime_factor_impl(n, res, true);
    sort(res.begin(),res.end());
    return res;
}

#endif

/**
 * @brief 素因数分解(Pollard Rho)
 */
