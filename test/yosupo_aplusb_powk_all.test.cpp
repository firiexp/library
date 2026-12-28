#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 1000;
#include "../math/modular/powk_all.cpp"

inline int power(int x, ll k) {
    int r = 1;
    for (int bit = 62; bit >= 0; --bit) {
        r = r * r % MOD;
        if ((k >> bit) & 1) r = r * (x % MOD) % MOD;
    }
    return r;
}

int main() {
    for (int n : {0, 1, 2, 3, 8, 9, 26, 27, 81, 243, 511, 512, 513, 728, 729, 730, 1752, 1753, 1754, 65537}) {
        for (ll k : {0LL, 1LL, 2LL, 3LL, 4LL, 13LL, 998244353LL, 1LL << 61, LLONG_MAX}) {
            auto a = powk_all(n, k);
            assert(int(a.size()) == n + 1 && a[0] == 0);
            for (int i = 1; i <= n; ++i) assert(a[i] == power(i, k));
        }
    }
}
