#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
using uint = unsigned;

#include "../math/modular/modint_base.cpp"
#include "../math/multiplicative/min25_sieve.cpp"
#include "../math/prime/linear_sieve.cpp"

template<class T>
inline void check_spike(T weight) {
    Min25Sieve<T> sieve(4096);
    vector<T> table(sieve.index(4096) + 1, weight);
    table[0] = table[1] = 0;
    auto result = sieve.sum(std::move(table), [&](int p, int e) {
        return p == 2 && e == 1 ? weight : T(0);
    });
    assert(result == weight + T(1));
}

inline void check_arbitrary_powers() {
    constexpr int limit = 100000;
    auto power = [](int p, int e) { return (19 * p + 5 * e) % 13 - 6; };
    vector<long long> primes(limit + 1), total(limit + 1);
    for (int x = 1; x <= limit; ++x) {
        int rest = x;
        long long value = 1;
        for (int p = 2; p * p <= rest; ++p) {
            if (rest % p) continue;
            int e = 0;
            do {
                rest /= p;
                ++e;
            } while (rest % p == 0);
            value *= power(p, e);
        }
        if (rest > 1) value *= power(rest, 1);
        primes[x] = primes[x - 1] + (x > 1 && rest == x ? value : 0);
        total[x] = total[x - 1] + value;
    }
    mt19937 rng(8923);
    for (int i = 0; i < 120; ++i) {
        int n = i == 0 ? limit : int(rng() % limit);
        Min25Sieve<long long> sieve(n);
        vector<long long> g(sieve.index(n) + 1);
        for (int d = 1; d <= n; d = n / (n / d) + 1) g[sieve.index(n / d)] = primes[n / d];
        auto got = sieve.sum(std::move(g), power);
        assert(got == total[n]);
    }
}

template<unsigned P>
inline void check_modular() {
    using T = modint<P>;
    constexpr int n = 32771;
    LinearSieve ref(n, true);
    mt19937 rng(104788);
    vector<unsigned> prime(n + 1), weight(n + 1), prefix(n + 1), primes(n + 1);
    vector<unsigned> terms(n + 1);
    weight[1] = prefix[1] = terms[1] = 1 % P;
    auto power = [&](int p, int e) { return (prime[p] + 73454321ULL * (e - 1)) % P; };
    unsigned sum = 1 % P;
    for (int i = 2; i <= n; ++i) {
        int p = ref.min_factor[i], k = i, e = 0;
        if (i == p) prime[i] = p == 2 ? P - 1 : p == 3 ? 0 : rng() % P;
        while (k % p == 0) k /= p, ++e;
        weight[i] = 1ULL * weight[i / p] * prime[p] % P;
        prefix[i] = (prefix[i - 1] + weight[i]) % P;
        primes[i] = (primes[i - 1] + prime[i]) % P;
        terms[i] = power(p, e) * terms[k] % P;
        sum = (sum + terms[i]) % P;
    }
    Min25Sieve<T> sieve(n);
    auto g = sieve.prime_sum([&](long long x) { return T(prefix[x]); });
    for (int d = 1; d <= n; d = n / (n / d) + 1) assert(g[sieve.index(n / d)].val == primes[n / d]);
    auto total = sieve.sum(std::move(g), [&](int p, int e) { return T(power(p, e)); });
    assert(total.val == sum);
}

int main() {
    check_modular<1>();
    check_modular<469762049>();
    check_modular<2147483647>();
    check_modular<1U << 31>();
#if defined(__SIZEOF_INT128__)
    using I = __int128_t;
    Min25Sieve<I> large(6);
    constexpr I low = numeric_limits<I>::lowest();
    vector<I> table{0, 0, -1, low, low};
    I result = large.sum(table, [](int p, int e) {
        if (p == 2) return I(e % 2 ? -1 : 1);
        return p == 3 ? low + 1 : I(0);
    });
    assert(result == 1);
#endif
    check_spike<int>(INT_MAX - 1);
    check_spike<long long>(LLONG_MAX - 1);
    check_spike<unsigned>(UINT_MAX - 1);
    check_spike<double>(1e12);
    check_arbitrary_powers();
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
    for (int r : {67, 100, 257, 999, 4096, 10000}) {
        for (int offset : {-1, 0, 1, r - 1, r, r + 1}) {
            long long n = 1LL * r * r + offset;
            Min25Sieve<long long> sieve(n);
            auto g = sieve.prime_sum([](long long x) { return x; });
            for (auto &x : g) x *= 2;
            auto ans = sieve.sum(std::move(g), [](int, int e) { return e + 1; });
            long long expected = 0;
            for (long long i = 1; i * i <= n; ++i) expected += 2 * (n / i - i) + 1;
            assert(ans == expected);
        }
    }
}
