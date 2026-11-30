#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../math/integer/extgcd.cpp"
#include "../math/integer/biginteger.cpp"

template<class T>
void check(T a, T b, T expected) {
    T x, y;
    T g = extgcd(a, b, x, y);
    assert(g == expected);
    assert(BigInteger(a) * x + BigInteger(b) * y == g);
}

template<class T>
void check_boundaries() {
    for (int a = -16; a <= 16; ++a) {
        for (int b = -16; b <= 16; ++b) {
            check(T(a), T(b), T(gcd(a, b)));
        }
    }
    T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    for (T v : {T(-1), T(1), T(-3), T(3), T(lo + 1), T(hi - 2), hi}) {
        check(lo, v, T(1));
        check(v, lo, T(1));
    }
    check(lo, T(2), T(2));
    check(T(-2), lo, T(2));
    check(lo + 1, T(0), hi);
    check(T(0), lo + 1, hi);
}

int main() {
    check_boundaries<long long>();
    check_boundaries<__int128>();
    __int128 large = __int128(1) << 100;
    check(__int128(1), __int128(1) << 64, __int128(1));
    for (int sign : {-1, 1}) {
        __int128 b = sign * (3 * large + 2);
        check(__int128(3), b, __int128(1));
        check(b, __int128(3), __int128(1));
    }
}
