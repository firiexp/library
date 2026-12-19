#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_TABLE_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_TABLE_CPP

#include "../../datastructure/container/hash_map.cpp"

class DiscreteLogarithmTable {
    using i128 = __int128_t;
    using SmallTable = HashMap<std::uint32_t, std::uint32_t>;
    using WideTable = HashMap<ll, ll>;
    ll mod_, divisor, width, giant_steps = 0, inverse_step = 0;
    std::variant<SmallTable, WideTable> exponents;
    std::vector<bool> possible_residues;

    std::size_t filter_index(ll value) const {
        return (value ^ (value >> 32)) & (possible_residues.size() - 1);
    }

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
        if (mod > UINT32_MAX) exponents.emplace<WideTable>();
        std::visit([&](auto &table) {
            table.reserve(offset + count);
            std::size_t bits = 64;
            while (bits / 8 < (std::size_t)(offset + count)) bits *= 2;
            possible_residues.resize(bits);
            ll cur = 1 % mod;
            for (ll e = 0; e < offset + count; ++e) {
                table[cur] = e;
                possible_residues[filter_index(cur)] = true;
                cur = multiply(cur, x);
            }
        }, exponents);
        if (after == start) return;
        giant_steps = (reduced - 1) / width;
        inverse_step = (ll)((i128)(start / divisor) * inverse(after / divisor, reduced) % reduced);
    }

    ll log(ll y) const {
        y %= mod_;
        if (y < 0) y += mod_;
        return std::visit([&](const auto &table) -> ll {
            if (auto first = table.find(y)) return *first;
            if (giant_steps == 0 || y == 0 || y % divisor != 0) return -1;
            ll cur = y;
            for (ll p = 1; p <= giant_steps; ++p) {
                cur = multiply(cur, inverse_step);
                if (cur == y) break;
                if (!possible_residues[filter_index(cur)]) continue;
                if (auto first = table.find(cur)) return p * width + *first;
            }
            return -1;
        }, exponents);
    }
};

#endif

/**
 * @brief modと底を固定した離散対数
 */
