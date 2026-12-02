#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular_equation/kth_root_mod.cpp"
#include "../math/modular/modinv.cpp"
#include "../math/modular/pow.cpp"
#include "../math/modular_equation/primitive_root.cpp"

ll power(ll x, ll k, ll p) {
    ll result = 1;
    for (int bit = 62; bit >= 0; --bit) {
        result = (__int128)result * result % p;
        if ((k >> bit) & 1) result = (__int128)result * x % p;
    }
    return result;
}

void check(ll k, ll y, ll p, bool exists) {
    ll root = kth_root_mod(k, y, p);
    if (exists) {
        assert(0 <= root && root < p);
        assert(power(root, k, p) == ((__int128)y % p + p) % p);
    } else {
        assert(root == -1);
    }
}

int main() {
    for (int p = 2; p <= 101; ++p) {
        bool prime = true;
        for (int i = 2; i * i <= p; ++i) {
            if (p % i == 0) prime = false;
        }
        if (!prime) continue;
        vector<int> powers(p, 1);
        for (int k = 0; k <= 2 * (p - 1); ++k) {
            vector<bool> exists(p);
            for (int x = 0; x < p; ++x) {
                exists[powers[x]] = true;
                powers[x] = powers[x] * x % p;
            }
            for (int y = 0; y < p; ++y) check(k, y, p, exists[y]);
        }
    }

    mt19937_64 rng(548);
    for (ll p : {2LL, 4294967311LL, (1LL << 61) - 1, 4179340454199820289LL,
                 9223372036854775549LL, 9223372036854775783LL}) {
        vector<ll> exponents{0, 1, 2, 3, 6, 9, 15, 30, 1LL << 45, p - 1, p, LLONG_MAX};
        for (int i = 0; i < 48; ++i) exponents.push_back(rng() >> 1);
        for (ll k : exponents) {
            check(k, power(rng() % p, k, p), p, true);
            for (ll y : {0LL, 1LL, -1LL, LLONG_MIN, LLONG_MAX, ll(rng() % p)}) {
                ll value = ((__int128)y % p + p) % p;
                bool exists = k == 0 ? value == 1 :
                    value == 0 || power(value, (p - 1) / gcd(k, p - 1), p) == 1;
                check(k, y, p, exists);
            }
        }
    }

    ll q = 899999921, p = 6 * q * q + 1;
    check(q, power(p / 2, q, p), p, true);
    check(q, 2, p, power(2, (p - 1) / q, p) == 1);
}
