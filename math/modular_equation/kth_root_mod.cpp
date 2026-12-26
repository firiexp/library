#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_KTH_ROOT_MOD_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_KTH_ROOT_MOD_CPP

#include "../../datastructure/container/hash_map.cpp"
#include "primitive_root.cpp"
#include "../modular/modinv.cpp"
#include "../modular/pow.cpp"

namespace kth_root_mod_detail {

inline ll multiply(ll a, ll b, ll p) {
    return (__uint128_t)a * b % p;
}

struct PrimeOrderLog {
    ll p, order, width, inverse_step;
    HashMap<ll, ll> baby;

    PrimeOrderLog(ll base, ll order, ll p)
        : p(p), order(order), width((ll)std::sqrt((long double)order) + 1),
          inverse_step(pow_(base, order - width, p)) {
        baby.reserve(width);
        ll x = 1;
        for (ll i = 0; i < width; ++i) {
            if (!baby.contains(x)) baby[x] = i;
            x = multiply(x, base, p);
        }
    }

    ll log(ll x) const {
        for (ll i = 0; i < order; i += width) {
            if (const ll *it = baby.find(x)) return i + *it;
            x = multiply(x, inverse_step, p);
        }
        assert(false);
        return -1;
    }
};

}

inline long long kth_root_mod(long long k, long long y, long long p) {
    using kth_root_mod_detail::multiply;
    assert(k >= 0 && p >= 2);
    y %= p;
    if (y < 0) y += p;
    if (k == 0) return y == 1 ? 1 : -1;
    if (y <= 1) return y;

    ll n = p - 1;
    k %= n;
    ll d = std::gcd(k, n), order = n / d;
    if (d > 1 && pow_(y, order, p) != 1) return -1;
    ll overlap = std::gcd(k, order);
    if (overlap == 1) return pow_(y, mod_inv(k, order), p);

    ll g = primitive_root(p);
    ll inverse_base = pow_(g, n - k, p);
    ll exponent = 0, place = 1;
    auto factors = prime_factor(overlap);
    factors.erase(std::unique(factors.begin(), factors.end()), factors.end());
    for (ll q : factors) {
        ll digit_base = pow_(inverse_base, order - order / q, p);
        kth_root_mod_detail::PrimeOrderLog table(digit_base, q, p);
        while (order % q == 0) {
            order /= q;
            ll digit = table.log(pow_(y, order, p));
            y = multiply(y, pow_(inverse_base, digit, p), p);
            exponent += digit * place;
            place *= q;
            inverse_base = pow_(inverse_base, q, p);
        }
    }
    ll tail = pow_(y, mod_inv(k, order), p);
    return multiply(pow_(g, exponent, p), tail, p);
}

#endif

/**
 * @brief 素数 mod 上での k 乗根
 */
