#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BINOM_MOD_PRIME_POWER_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BINOM_MOD_PRIME_POWER_CPP

namespace binom_prime_power_detail {
struct Divisor {
    static_assert(is_unsigned_v<ull> && numeric_limits<ull>::digits == 64);
    static_assert(is_signed_v<ll> && numeric_limits<ll>::digits == 63);
    ull divisor, reciprocal;
    int shift;

    explicit Divisor(ull d) : divisor(d) {
        assert(2 <= d && d <= INT_MAX);
        shift = 63 - __builtin_clzll(d - 1);
        reciprocal = ((__uint128_t(1) << (64 + shift)) + d - 1) / d;
    }

    pair<ull, ull> divmod(ull value) const {
        assert(value <= LLONG_MAX);
        ull quotient = ull((__uint128_t(value) * reciprocal) >> 64) >> shift;
        return {quotient, value - quotient * divisor};
    }

    ull rem(ull value) const { return divmod(value).second; }
};
}

struct BinomModPrimePower {
    ll p, mod;
    int q;
    ll block_prod;
    vector<ll> ppow;
    vector<int> prod;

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

    ull multiply_digit(ull value, ll a, ll b, ll c) const {
        ull numerator = value * prod[a];
        ull inverse = ull(prod[mod - 1 - b]) * prod[mod - 1 - c];
        if (mod <= (1LL << 15)) return reduce(numerator * inverse);
        return reduce(reduce(numerator) * reduce(inverse));
    }

    ll binary_binom(ll n, ll k) const {
        if (q == 1) return (n & k) == k;
        ll r = n - k;
        int e = __builtin_popcountll(k) + __builtin_popcountll(r) - __builtin_popcountll(n);
        if (e >= q) return 0;
        if (e == q - 1) return ppow[e];
        ll period = mod >> e;
        ull mask = period - 1, x = 1;
        bool negative = n & 1;
        while (k || n != r) {
            if (period == 4 && ((n ^ k ^ r) & period)) negative = !negative;
            x *= ull(prod[n & mask]) * prod[~ull(k) & mask] * prod[~ull(r) & mask];
            n >>= 1;
            k >>= 1;
            r >>= 1;
        }
        negative ^= n & 1;
        return ((negative ? -x : x) & mask) << e;
    }

public:
    explicit BinomModPrimePower(ll prime, int exponent)
        : p(prime), mod(1), q(exponent), prime_div(prime) {
        assert(1 <= q && q < numeric_limits<int>::digits);
        ppow.assign(q + 1, 1);
        for (int i = 0; i < q; ++i) {
            assert(mod <= INT_MAX / p);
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
            for (int i = 1; i < mod; ++i) {
                if (i == multiple) {
                    prod[i] = prod[i - 1];
                    multiple += p;
                } else {
                    prod[i] = reduce(ull(prod[i - 1]) * i);
                }
            }
            prod[mod] = prod[mod - 1];
        }
    }

    pair<ll, ll> factorial(ll n) const {
        assert(n >= 0);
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
        if (p == 2) return binary_binom(n, k);
        ull x = 1;
        bool negative = n & 1;
        if (q == 1) {
            while (k) {
                auto [next_n, a] = prime_div.divmod(n);
                auto [next_k, b] = prime_div.divmod(k);
                if (b > a) return 0;
                x = multiply_digit(x, a, b, a - b);
                n = next_n;
                k = next_k;
            }
            negative ^= n & 1;
            return negative ? mod - x : x;
        }
        int e = 0, borrow = 0;
        while (k || borrow) {
            auto [next_n, a] = prime_div.divmod(n);
            auto [next_k, b] = prime_div.divmod(k);
            int next_borrow = a < b + borrow;
            e += next_borrow;
            if (e >= q) return 0;
            ll u = reduce(n), v = reduce(k);
            ll w = u - v - borrow;
            negative ^= w < 0;
            x = multiply_digit(x, u, v, w < 0 ? w + mod : w);
            n = next_n;
            k = next_k;
            borrow = next_borrow;
        }
        negative ^= n & 1;
        return reduce((negative ? mod - x : x) * ppow[e]);
    }

    ll modulus() const { return mod; }
};

#endif

/**
 * @brief 二項係数(mod p^q)
 */
