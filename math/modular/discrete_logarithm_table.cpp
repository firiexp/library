#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_DISCRETE_LOGARITHM_TABLE_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_DISCRETE_LOGARITHM_TABLE_CPP

class DiscreteLogarithmTable {
    using i128 = __int128_t;
    ll mod_, divisor, width, giant_steps = 0, inverse_step = 0;
    std::unordered_map<ll, ll> exponents;

    ll multiply(ll a, ll b) const {
        return (ll)((i128)a * b % mod_);
    }

    static ll inverse(ll a, ll mod) {
        ll b = mod;
        i128 u = 1, v = 0;
        while (b) {
            ll q = a / b;
            ll next = a % b;
            a = b;
            b = next;
            i128 coefficient = u - (i128)q * v;
            u = v;
            v = coefficient;
        }
        if (u < 0) u += mod;
        return (ll)u;
    }

public:
    DiscreteLogarithmTable(ll x, ll mod, ll baby_steps = 0) : mod_(mod) {
        assert(mod >= 1 && baby_steps >= 0);
        x %= mod;
        if (x < 0) x += mod;
        ll reduced = mod, start = 1 % mod, offset = 0;
        ll g = std::gcd(x, reduced);
        while (g > 1) {
            start = multiply(start, x);
            ++offset;
            reduced /= g;
            g = std::gcd(reduced % g, g);
        }
        divisor = mod / reduced;
        width = baby_steps ? std::min(baby_steps, reduced) : (ll)std::sqrt((long double)reduced) + 1;
        ll after = start, count = 0;
        do {
            after = multiply(after, x);
            ++count;
        } while (count < width && after != start);
        exponents.reserve(2 * (size_t)(offset + count));
        ll cur = 1 % mod;
        for (ll e = 0; e < offset + count; ++e) {
            exponents.emplace(cur, e);
            cur = multiply(cur, x);
        }
        if (after == start) return;
        giant_steps = (reduced - 1) / width;
        inverse_step = (ll)((i128)(start / divisor) * inverse(after / divisor, reduced) % reduced);
    }

    ll log(ll y) const {
        y %= mod_;
        if (y < 0) y += mod_;
        auto first = exponents.find(y);
        if (first != exponents.end()) return first->second;
        if (giant_steps == 0 || y == 0 || y % divisor != 0) return -1;
        ll cur = y;
        for (ll p = 1; p <= giant_steps; ++p) {
            cur = multiply(cur, inverse_step);
            if (cur == y) break;
            auto it = exponents.find(cur);
            if (it != exponents.end()) return p * width + it->second;
        }
        return -1;
    }
};

#endif

/**
 * @brief modと底を固定した離散対数
 */
