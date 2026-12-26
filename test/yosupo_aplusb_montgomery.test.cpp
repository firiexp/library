#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/internal/montgomery.cpp"

using U64 = unsigned long long;

inline U64 product(U64 a, U64 b, U64 m) {
#ifdef __SIZEOF_INT128__
    return static_cast<unsigned __int128>(a) * b % m;
#else
    U64 z = 0;
    a %= m;
    while (b) {
        if (b & 1) z = z >= m - a ? z - (m - a) : z + a;
        a = a >= m - a ? a - (m - a) : a + a;
        b >>= 1;
    }
    return z;
#endif
}

template<class U, bool lazy>
inline void check(U m, mt19937_64 &rng) {
    modular_detail::Montgomery<U, lazy> r(m);
    auto valid = [&](U x, U z) {
        assert(x < (lazy ? m * 2 : m));
        assert(r.decode(x) == z);
        assert(r.is_one(x) == (z == 1));
    };
    valid(r.one, 1);
    for (U a : {U(0), U(1), U(2), U(m / 2), U(m - 1), m, U(-1), U(rng())}) {
        U x = r.encode(a);
        valid(x, a % m);
        for (U b : {U(0), U(1), U(m - 1), m, U(-1), U(rng())})
            valid(r.mul(x, r.encode(b)), product(a, b, m));
        U64 e = rng();
        U z = 1, w = a % m;
        for (U64 i = e; i; i >>= 1) {
            if (i & 1) z = product(z, w, m);
            w = product(w, w, m);
        }
        valid(r.power(x, e), z);
        valid(r.power(x, 0), 1);
    }
}

template<class U>
inline void test() {
    mt19937_64 rng(654373);
    constexpr U M = numeric_limits<U>::max();
    for (U m : {U(3), U(5), U(65537), U(998244353), U(2013265921), U(M / 4),
                U(M / 4 + 2), U(M / 2), U(M / 2 + 2), U(M - 2), M}) {
        check<U, false>(m, rng);
        if (m <= M / 4) check<U, true>(m, rng);
    }
    for (int i = 0; i < 500; ++i) {
        U m = max(U(3), U(rng()) | U(1));
        check<U, false>(m, rng);
        check<U, true>(max(U(3), U(m / 4) | U(1)), rng);
    }
}

int main() {
    test<unsigned>();
    test<U64>();
}
