#define STANDALONE

#include <cassert>
#include <limits>
#include <type_traits>
#include <vector>
using std::vector;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular_equation/tetration.cpp"

void check(ll a, ll n, ll mod, ll residue, bool reaches_mod) {
    assert(tetration(a, n, mod) == residue);
    bool large = !reaches_mod;
    ull lifted = tetration(a, n, mod, large);
    assert(large == reaches_mod);
    assert(lifted == static_cast<ull>(residue) + (reaches_mod ? mod : 0));
}

inline ll clip(ll a, ll n, ll bound) {
    if (a == 0) return !(n & 1);
    if (a == 1) return 1;
    ll x = 1;
    while (n-- && x < bound) {
        ll e = x;
        x = 1;
        while (e-- && x < bound) x = x > bound / a ? bound : x * a;
    }
    return x;
}

inline ll oracle(ll a, ll n, ll mod) {
    if (mod == 1) return 0;
    if (n == 0) return 1;
    vector<ll> first(mod, -1), seq;
    ll x = 1;
    while (first[x] == -1) {
        first[x] = seq.size();
        seq.push_back(x);
        x = x * (a % mod) % mod;
    }
    ll start = first[x], len = ll(seq.size()) - start;
    ll e = clip(a, n - 1, seq.size());
    if (e < ll(seq.size())) return seq[e];
    ll r = oracle(a, n - 1, len);
    return seq[start + (r + len - start % len) % len];
}

int main() {
    constexpr ll limit = std::numeric_limits<ll>::max();
    for (ll a = 0; a <= 20; ++a) {
        for (ll n : {3LL, 4LL, 5LL, 6LL, 9LL, limit - 1, limit}) {
            for (ll m = 1; m <= 160; ++m) {
                check(a, n, m, oracle(a, n, m), clip(a, n, m) == m);
            }
        }
    }
    for (ll m = 1; m <= 500; ++m) {
        check(limit, limit, m, oracle(limit, limit, m), true);
    }
    for (ll a = 0; a <= 15; ++a) {
        ll power = 1;
        for (ll i = 0; i < a; ++i) power *= a;
        for (ll mod = 1; mod <= 160; ++mod) {
            check(a, 0, mod, 1 % mod, 1 >= mod);
            check(a, 1, mod, a % mod, a >= mod);
            check(a, 2, mod, power % mod, power >= mod);
        }
    }
    for (ll mod = 65535; mod <= 65537; ++mod) {
        check(2, 4, mod, 65536 % mod, 65536 >= mod);
    }
    for (ll m = 7625597484986LL; m <= 7625597484988LL; ++m) {
        check(3, 3, m, 7625597484987LL % m, 7625597484987LL >= m);
    }
    check(1LL << 32, 2, 998244353, 122371506, true);
    check(5000000000LL, 2, 10, 0, true);
    check(limit, 1, limit - 1, 1, true);
    check(limit, 2, limit - 24, 86762353606963200LL, true);
    check(31, 3, limit, 8732241942972972063LL, true);
    check(49, 3, limit, 5920772039431037537LL, true);
    check(3, 4, 1LL << 62, 2487664236534860091LL, true);
    check(0, limit, 1, 0, false);
    check(0, limit - 1, 1, 0, true);
    check(1, limit, limit, 1, false);
    check(2, limit, 1LL << 62, 0, true);
    check(limit - 1, limit, limit, 1, true);
}
