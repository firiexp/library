#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/multiplicative/min25_sieve.cpp"

int main() {
    const int limit = 4097;
    LinearSieve ref(limit, true, true, true);
    vector<long long> count(limit + 1), primes(limit + 1), phi(limit + 1), mu(limit + 1);
    for (int x = 1; x <= limit; ++x) {
        count[x] = count[x - 1] + ref.is_prime(x);
        primes[x] = primes[x - 1] + (ref.is_prime(x) ? x : 0);
        phi[x] = phi[x - 1] + ref.phi[x];
        mu[x] = mu[x - 1] + ref.mobius[x];
    }
    for (int n = 0; n <= limit; ++n) {
        Min25Sieve<long long> sieve(n);
        auto g = sieve.prime_sum([](long long x) { return x; });
        auto h = sieve.prime_sum([](long long x) { return x * (x + 1) / 2; });
        for (int i = 1; i <= n + 1; ++i) {
            int x = n / i;
            assert(g[sieve.index(x)] == count[x]);
            assert(h[sieve.index(x)] == primes[x]);
        }
        for (size_t i = 0; i < g.size(); ++i) {
            h[i] -= g[i];
            g[i] = -g[i];
        }
        auto a = sieve.sum(h, [&](int p, int e) {
            assert(ref.is_prime(p) && e >= 1);
            long long x = p - 1;
            for (int i = 1; i < e; ++i) x *= p;
            assert(x / (p - 1) * p <= n);
            return x;
        });
        auto b = sieve.sum(g, [](int, int e) { return e == 1 ? -1 : 0; });
        assert(a == phi[n] && b == mu[n]);
    }
}
