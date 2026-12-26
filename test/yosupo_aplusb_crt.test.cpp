#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/crt.cpp"
#include "../math/integer/extgcd.cpp"
#include "../math/modular/modinv.cpp"
#include "../math/modular/pow.cpp"
#include "../math/modular_equation/garner.cpp"

inline constexpr ll low = numeric_limits<ll>::min();
inline constexpr ll high = numeric_limits<ll>::max();

void self_check() {
    auto check = [](vector<pair<ll, ll>> equations) {
        ll modulus = 1;
        for (auto [r, m] : equations) modulus = lcm(modulus, m);
        pair<ll, ll> expected{0, 0};
        for (ll x = 0; x < modulus; ++x) {
            bool valid = true;
            for (auto [r, m] : equations) valid &= (x - r % m) % m == 0;
            if (valid) {
                expected = {x, modulus};
                break;
            }
        }
        assert(CRT(equations) == expected);
        reverse(equations.begin(), equations.end());
        assert(CRT(equations) == expected);
    };
    check({});
    check({{2, 3}, {-4, 3}});
    check({{1, 2}, {0, 4}});
    check({{low, 7}, {high, 5}});
    check({{high, 1}});
    auto check_large = [](ll r, ll m, ll s, ll n) {
        ll count = m / gcd(m, n);
        assert(count <= high / n);
        ll modulus = count * n;
        r %= m;
        if (r < 0) r += m;
        s %= n;
        if (s < 0) s += n;
        pair<ll, ll> expected{0, 0};
        for (ll k = 0; k < count; ++k) {
            ll x = k * n + s;
            if (x % m == r) {
                expected = {x, modulus};
                break;
            }
        }
        assert(CRT({{r, m}, {s, n}}) == expected);
        assert(CRT({{s, n}, {r, m}}) == expected);
    };
    check_large(0, 2, 4000000000000000000LL, 4000000000000000001LL);
    check_large(low, 1, low, high);
    check_large(0, 2, 1, high - 1);
    check_large(low, 7, high, high);
    for (int m = 1; m <= 16; ++m) for (int n = 1; n <= 16; ++n) {
        for (int r = 0; r < m; ++r) for (int s = 0; s < n; ++s) {
            check({{r - m, m}, {s + n, n}});
        }
    }
    mt19937 rng(61);
    for (int tc = 0; tc < 3000; ++tc) {
        vector<pair<ll, ll>> equations(rng() % 5);
        for (auto &[r, m] : equations) {
            r = int(rng() % 201) - 100;
            m = 1 + rng() % 10;
        }
        check(equations);
    }
    mt19937_64 rng64(398);
    for (int tc = 0; tc < 3000; ++tc) {
        ll m = 1 + rng64() % 32;
        ll n = high / m - rng64() % 1000;
        ll r = tc % 2 ? low + tc : high - tc;
        ll s = tc % 3 ? low + tc : high - tc;
        check_large(r, m, s, n);
    }
    for (int tc = 0; tc < 20000; ++tc) {
        ll m = 2 + rng64() % 3037000498LL;
        ll n = high / m - rng64() % 40000;
        if (tc % 4 == 0) {
            ll d = 1 + rng64() % (high / (149 * 113));
            m = 149 * d;
            n = 113 * d;
        }
        ll l = lcm(m, n);
        ll x = tc % 5 ? ll(rng64() % l) : l - 1;
        pair<ll, ll> expected{x, l};
        ll r = x % m - m, s = x % n;
        assert(CRT({{r, m}, {s, n}, {x, 1}}) == expected);
        assert(CRT({{s, n}, {r, m}, {r, m}}) == expected);
        if (gcd(m, n) > 1) assert((CRT({{r, m}, {s + 1, n}}) == pair<ll, ll>{}));
    }
    ll a = 3037000497, b = a + 2;
    for (ll x : {0LL, 1LL, a * b - 2, a * b - 1}) {
        assert((CRT({{x % a, a}, {x % b, b}}) == pair<ll, ll>{x, a * b}));
    }
    assert((CRT({{low, high}, {-1, high}}) == pair<ll, ll>{high - 1, high}));
    assert((CRT({{0, high}, {1, high}}) == pair<ll, ll>{}));
}

int main() {
    self_check();
}
