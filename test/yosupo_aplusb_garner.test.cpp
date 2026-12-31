#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/garner.cpp"
#include "../math/modular_equation/garner.cpp"
#include "../math/modular/pow.cpp"
#include "../math/modular/modinv.cpp"
#include "../math/integer/extgcd.cpp"
#include "../math/modular_equation/crt.cpp"
#include "../math/integer/biginteger_shift.cpp"

inline constexpr ll low = numeric_limits<ll>::min();
inline constexpr ll high = numeric_limits<ll>::max();

inline void self_check() {
    auto check = [](vector<pair<ll, ll>> equations, ll mod) {
        ll modulus = 1;
        for (auto [r, m] : equations) modulus *= m;
        ll expected = -1;
        for (ll x = 0; x < modulus; ++x) {
            bool valid = true;
            for (auto [r, m] : equations) valid &= (x - r % m) % m == 0;
            if (valid) {
                expected = x % mod;
                break;
            }
        }
        assert(expected >= 0);
        assert(Garner(equations, mod) == expected);
        reverse(equations.begin(), equations.end());
        assert(Garner(equations, mod) == expected);
    };
    check({}, 1);
    check({}, 7);
    check({{-4, 3}}, 5);
    check({{low, 7}, {high, 5}}, 35);
    check({{high, 1}, {-4, 3}}, 3);
    mt19937 rng(61);
    for (int tc = 0; tc < 3000; ++tc) {
        vector<ll> mods{1, 4, 5, 7, 9};
        shuffle(mods.begin(), mods.end(), rng);
        vector<pair<ll, ll>> equations(rng() % 6);
        for (int i = 0; i < int(equations.size()); ++i)
            equations[i] = {int(rng() % 201) - 100, mods[i]};
        check(equations, 1 + rng() % 30);
    }
}

inline void check_large() {
    vector<ll> moduli{high, high - 1, high - 2};
    BigInteger product = BigInteger(moduli[0]) * moduli[1] * moduli[2];
    for (const BigInteger &x : {product - 1, product / 3, (BigInteger(1) << 150) + 42}) {
        vector<pair<ll, ll>> equations;
        for (ll m : moduli) {
            ll r = (x % m).to_integral<ll>().value();
            equations.emplace_back(r - m, m);
        }
        vector<pair<ll, ll>> reversed(equations.rbegin(), equations.rend());
        for (ll mod : {1LL, 14LL, high - 3, high}) {
            assert(Garner(equations, mod) == x % mod);
            assert(Garner(reversed, mod) == x % mod);
        }
    }
}

inline ll read_bits(const vector<int> &bits, ll mod) {
    unsigned long long r = 0;
    for (int b : bits) {
        r = 2 * r + b;
        if (r >= static_cast<unsigned long long>(mod)) r -= mod;
    }
    return r;
}

inline void check_bits() {
    mt19937_64 rng(5219);
    for (int tc = 0; tc < 320; ++tc) {
        vector<ll> ms;
        int width = 0;
        int n = tc < 12 ? tc + 1 : 1 + int(rng() % 25);
        while (int(ms.size()) < n) {
            ll m = 1 + ll(rng() % (tc % 2 ? high : 4294967295LL));
            if (tc % 5 == 0 && ms.size() % 3 == 0) m = 1;
            bool coprime = true;
            for (ll v : ms) coprime &= gcd(v, m) == 1;
            if (!coprime) continue;
            ms.push_back(m);
            for (ll v = m; v > 1; v >>= 1) ++width;
        }
        vector<int> bits(width);
        for (int &v : bits) v = int(rng() & 1);
        vector<pair<ll, ll>> equations;
        for (ll m : ms) {
            ll r = read_bits(bits, m);
            equations.emplace_back(rng() & 1 ? r : r - m, m);
        }
        shuffle(equations.begin(), equations.end(), rng);
        for (ll m : {1LL, 2LL, 998244353LL, 4294967295LL, high, high - 1,
                     ms.back(), 1 + ll(rng() % high)}) {
            assert(Garner(equations, m) == read_bits(bits, m));
        }
    }
}

int main() {
    self_check();
    check_large();
    check_bits();
}
