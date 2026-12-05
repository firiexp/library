#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#include "../math/multiplicative/mobius_mu.cpp"
#include "../math/multiplicative/mobius_mu.cpp"

int main() {
    assert(mobius_mu(1) == 1);
    assert(mobius_mu(4) == 0);
    assert(mobius_mu(12) == 0);
    assert(mobius_mu(6) == 1);
    assert(mobius_mu(30) == -1);

    constexpr int limit = 20000;
    vector<int> divisor_sum(limit + 1);
    for (int n = 1; n <= limit; ++n) {
        int mu = mobius_mu(n);
        assert(divisor_sum[n] + mu == (n == 1));
        for (int m = 2 * n; m <= limit; m += n) divisor_sum[m] += mu;
    }

    constexpr ll p = 3037000493, q = 3037000453;
    assert(mobius_mu(p * q) == 1);
    assert(mobius_mu(p * p) == 0);
    assert(mobius_mu(9223372036854775783LL) == -1);
    assert(mobius_mu(LLONG_MAX - 1) == 1);
    assert(mobius_mu(LLONG_MAX) == 0);
}
