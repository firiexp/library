#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BINOM_MOD_PRIME_POWER_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BINOM_MOD_PRIME_POWER_CPP

#include "../modular/modinv.cpp"

namespace binom_prime_power_detail {
struct Divisor {
    ull divisor;
    ull reciprocal;

    explicit Divisor(ull d) : divisor(d), reciprocal(numeric_limits<ull>::max() / d) {}

    pair<ull, ull> divmod(ull value) const {
        ull quotient = (__uint128_t(value) * reciprocal) >> 64;
        ull remainder = value - quotient * divisor;
        bool correct = remainder >= divisor;
        return {quotient + correct, remainder - (correct ? divisor : 0)};
    }

    ull rem(ull value) const { return divmod(value).second; }
};
}

struct BinomModPrimePower {
    ll p, mod;
    int q;
    ll block_prod;
    vector<ll> ppow;
    vector<int> prod, inv_prod;

private:
    binom_prime_power_detail::Divisor prime_div, modulus_div{2};

    ull reduce(ull x) const {
        return modulus_div.rem(x);
    }

    ll multiply_factorial(ll value, ll n) const {
        auto [blocks, index] = modulus_div.divmod(n);
        if (block_prod != 1 && (blocks & 1)) value = mod - value;
        return reduce(ull(value) * prod[index]);
    }

    ll binary_factorial(ll n) const {
        ll x = 1;
        ull mask = mod - 1;
        for (; n; n >>= 1) {
            if (q == 2 && (n & mod)) x = mod - x;
            x = ull(x) * prod[n & mask] & mask;
        }
        return x;
    }

    ll finish(ll a, ll b, ll c, ll e) const {
        ll x = reduce(ull(b) * c);
        return reduce(reduce(ull(a) * mod_inv(x, mod)) * ppow[e]);
    }

public:
    explicit BinomModPrimePower(ll prime, int exponent)
        : p(prime), mod(1), q(exponent), ppow(exponent + 1, 1), prime_div(prime) {
        for (int i = 0; i < q; ++i) {
            mod *= p;
            ppow[i + 1] = mod;
        }
        modulus_div = binom_prime_power_detail::Divisor(mod);
        block_prod = (p == 2 && q >= 3 ? 1 : mod - 1);
        prod.assign(mod + 1, 1);
        if (p == 2) {
            for (int i = 1; i < mod; i += 2) {
                prod[i] = prod[i + 1] = (ull(prod[i - 1]) * i) & (mod - 1);
            }
        } else {
            ll multiple = p;
            for (int i = 1; i <= mod; ++i) {
                if (i == multiple) {
                    prod[i] = prod[i - 1];
                    multiple += p;
                } else {
                    prod[i] = reduce(ull(prod[i - 1]) * i);
                }
            }
        }
        if (q == 1) {
            inv_prod.resize(p);
            inv_prod[p - 1] = mod_inv<ll>(prod[p - 1], p);
            for (int i = p - 1; i > 0; --i) {
                inv_prod[i - 1] = reduce(ull(inv_prod[i]) * i);
            }
        }
    }

    pair<ll, ll> factorial(ll n) const {
        if (p == 2) return {binary_factorial(n), n - __builtin_popcountll(n)};
        ll x = 1, e = 0;
        while (n) {
            x = multiply_factorial(x, n);
            n = prime_div.divmod(n).first;
            e += n;
        }
        return {x, e};
    }

    ll C(ll n, ll k) const {
        if (k < 0 || k > n) return 0;
        if (k == 0 || k == n) return 1;
        k = min(k, n - k);
        if (p == 2) {
            if (q == 1) return (n & k) == k;
            ll r = n - k;
            int e = __builtin_popcountll(k) + __builtin_popcountll(r) - __builtin_popcountll(n);
            if (e >= q) return 0;
            ll a = binary_factorial(n), b = binary_factorial(k), c = binary_factorial(r);
            ull mask = mod - 1;
            ll denominator = (ull(b) * c) & mask;
            ull unit = (ull(a) * mod_inv(denominator, mod)) & mask;
            return (unit * ppow[e]) & mask;
        }
        if (q == 1) {
            ll x = 1;
            while (k) {
                auto [next_n, a] = prime_div.divmod(n);
                auto [next_k, b] = prime_div.divmod(k);
                if (b > a) return 0;
                x = reduce(ull(x) * prod[a]);
                x = reduce(ull(x) * inv_prod[b]);
                x = reduce(ull(x) * inv_prod[a - b]);
                n = next_n;
                k = next_k;
            }
            return x;
        }
        ll a = 1, b = 1, c = 1, r = n - k;
        int e = 0;
        while (n) {
            ll next_n = prime_div.divmod(n).first;
            ll next_k = prime_div.divmod(k).first;
            ll next_r = prime_div.divmod(r).first;
            e += next_n - next_k - next_r;
            if (e >= q) return 0;
            a = multiply_factorial(a, n);
            if (k) b = multiply_factorial(b, k);
            if (r) c = multiply_factorial(c, r);
            n = next_n;
            k = next_k;
            r = next_r;
        }
        return finish(a, b, c, e);
    }

    ll modulus() const { return mod; }
};

#endif

/**
 * @brief 二項係数(mod p^q)
 */
