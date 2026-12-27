#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/modular/pow.cpp"

using ull = unsigned long long;

inline ull product(ull a, ull b, ull m) {
#ifdef __SIZEOF_INT128__
    return static_cast<unsigned __int128>(a) * b % m;
#else
    ull r = 0;
    for (; b; b >>= 1) {
        if (b & 1) r += r >= m - a ? a - m : a;
        a += a >= m - a ? a - m : a;
    }
    return r;
#endif
}

inline ull reference_power(ull a, ull n, ull m) {
    ull r = 1 % m;
    for (int i = 63; i >= 0; --i) {
        r = product(r, r, m);
        if ((n >> i) & 1) r = product(r, a % m, m);
    }
    return r;
}

template<class T>
void self_check() {
    for (T m = 1; m <= 200; ++m) {
        T first = 0;
        if constexpr (is_signed_v<T>) first = -100;
        for (T a = first; a <= 100; ++a) {
            T expected = 1 % m;
            for (T n = 0; n <= 30; ++n) {
                assert(pow_(a, n, m) == expected);
                expected = expected * a % m;
                if constexpr (is_signed_v<T>) {
                    if (expected < 0) expected += m;
                }
            }
        }
    }
    vector<T> bases = {0, 1, 2, numeric_limits<T>::max()};
    if constexpr (is_signed_v<T>) {
        bases.push_back(-1);
        bases.push_back(-2);
        bases.push_back(numeric_limits<T>::min());
    }
    vector<T> moduli = {1, 2, 5, 998244353, numeric_limits<T>::max()};
    for (T a : bases) for (T m : moduli) {
        T base = a % m;
        if (base < 0) base += m;
        T expected = 1 % m;
        for (T n = 0; n <= 64; ++n) {
            assert(pow_(a, n, m) == expected);
            expected = product(expected, base, m);
        }
    }
}

int main() {
    self_check<int>();
    self_check<unsigned>();
    self_check<long long>();
    self_check<ull>();
    mt19937_64 rng(712907);
    vector<ull> moduli = {~0ULL, ~0ULL - 1, 4294967291, 4294967295, 4294967297};
    for (int i = 1; i < 64; ++i) {
        moduli.push_back(1ULL << i);
        moduli.push_back((1ULL << i) - 1);
        moduli.push_back((1ULL << i) + 1);
        moduli.push_back((rng() | 1) << i);
    }
    for (ull m : moduli) {
        for (ull a : {ull(rng()), ~0ULL, m - 1}) {
            for (ull n : {2ULL, 3ULL, 31ULL, 255ULL, 256ULL, 262143ULL, 262144ULL, ull(rng()), ~0ULL}) {
                assert(pow_(a, n, m) == reference_power(a, n, m));
            }
        }
    }
    for (int i = 0; i < 10000; ++i) {
        ull m = rng() >> (i % 64), n = rng(), a = rng();
        if (m) assert(pow_(a, n, m) == reference_power(a, n, m));
    }
#ifdef __SIZEOF_INT128__
    using U = unsigned __int128;
    using I = __int128;
    U x = (U(1) << 100) + 7, m = (U(1) << 126) - 1;
    U n = (U(1) << 96) + 2;
    assert(pow_(x, U(2), m) == (U(1) << 74) + (U(7) << 101) + 49);
    assert(pow_(U(2), n, m) == U(1) << (n % 126));
    assert(pow_(~U(1), ~U(0), ~U(0)) == ~U(1));
    I lim = numeric_limits<I>::max();
    assert(pow_(numeric_limits<I>::min(), lim, lim) == lim - 1);
#endif
}
