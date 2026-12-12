#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/prime/get_prime2.cpp"

template<class T>
void check_large(mt19937_64& rng) {
    const T hi = numeric_limits<T>::max();
    const T mid = hi / 2 + 1;
    auto check = [&](T n) {
        ExactDiv<T> d(n);
        T multiple = hi - hi % n;
        for (T x : vector<T>{0, 1, T(n - 1), n, T(n + 1), T(mid - 1), mid,
                              T(multiple - 1), multiple, T(hi - 1), hi, T(rng())}) {
            assert(d.divide(x) == (x % n == 0));
        }
    };
    for (T n : vector<T>{1, 2, 3, 5, T(mid - 1), T(mid + 1), T(hi - 2), hi}) check(n);
    for (int i = 0; i < 10000; ++i) check(T(rng() | 1));
}

int main() {
    for (int n = 1; n <= 255; ++n) {
        if (n != 2 && n % 2 == 0) continue;
        ExactDiv<uint8_t> d(n);
        for (int x = 0; x <= 255; ++x) assert(d.divide(x) == (x % n == 0));
    }
    mt19937_64 rng(778);
    check_large<uint16_t>(rng);
    check_large<uint32_t>(rng);
    check_large<uint64_t>(rng);
}
