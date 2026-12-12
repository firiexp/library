#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
constexpr int MOD = 101;

#include "../math/modular/power_sum.cpp"

int main() {
    for (int k = 0; k <= MOD - 2; ++k) {
        int sum = 0;
        for (int n = 0; n <= 500; ++n) {
            if (n > 0) {
                int term = 1;
                for (int j = 0; j < k; ++j) term = term * n % MOD;
                sum = (sum + term) % MOD;
            }
            assert(power_sum(n, k) == sum);
        }
    }
    for (ll n : {0LL, 100LL, 101LL, 102LL, LLONG_MAX - 1, LLONG_MAX}) {
        mint x(n);
        mint triangle = x * (x + 1) / 2;
        assert(power_sum(n, 0) == x);
        assert(power_sum(n, 1) == triangle);
        assert(power_sum(n, 2) == triangle * (2 * x + 1) / 3);
        assert(power_sum(n, 3) == triangle * triangle);
    }
    assert(power_sum(LLONG_MAX, 2) == 100);
}
