#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/prime/get_prime_wheel.cpp"
#include "../math/prime/get_prime.cpp"
#include "../math/prime/linear_sieve.cpp"

void self_check() {
    vector<bool> sieve(100001, true);
    sieve[0] = sieve[1] = false;
    for (int p = 2; p * p <= 100000; ++p) if (sieve[p])
        for (int x = p * p; x <= 100000; x += p) sieve[x] = false;
    vector<int> expected;
    for (int n = 0; n <= 100000; ++n) {
        if (sieve[n]) expected.push_back(n);
        if (n <= 10000 || n % 30 <= 1 || n % 30 == 29) assert(get_prime(n) == expected);
    }
    assert(get_prime(-1).empty());
    assert(get_prime(numeric_limits<int>::min()).empty());
    assert(LinearSieve(10000).primes == get_prime(10000));
    for (int p = 7; p <= 313; ++p) if (sieve[p]) {
        for (int n = p * p - 1; n <= p * p + 1; ++n) {
            vector<int> prefix;
            for (int x = 2; x <= n; ++x) if (sieve[x]) prefix.push_back(x);
            assert(get_prime(n) == prefix);
        }
    }
}

void check_sampling(int n, int a, int b) {
    PrimeWheelSieve all(n), sampled(n, a, b);
    vector<int> expected;
    for (long long i = b; i < (long long)all.primes.size(); i += a) {
        expected.push_back(all.primes[i]);
    }
    assert(all.count == (int)all.primes.size() && all.picked.empty());
    assert(sampled.count == all.count && sampled.primes.empty());
    assert(sampled.picked == expected);
}

inline void check_blocks() {
    constexpr int m = 2400000;
    vector<bool> prime(m + 1, true);
    vector<int> expected;
    for (int p = 2; p <= m; ++p) if (prime[p]) {
        expected.push_back(p);
        if (p <= m / p) for (int i = p * p; i <= m; i += p) prime[i] = false;
    }
    for (int base : {251, 31 * 31, 30 * 12673, 30 * 17017, 30 * 32768, 997 * 997,
                     60 * 32768, 1471 * 1471, m - 250}) {
        for (int d : {-241, -1, 0, 1, 6, 7, 8, 239, 240}) {
            int n = base + d;
            auto end = upper_bound(expected.begin(), expected.end(), n);
            auto all = get_prime(n);
            assert(equal(all.begin(), all.end(), expected.begin(), end));
        }
    }
    for (int a : {1, 2, 61, 32768, numeric_limits<int>::max()}) {
        for (int b : {0, 1, 2, 3, 81000, 175000, 200000, numeric_limits<int>::max()}) {
            check_sampling(m, a, b);
        }
    }
}

inline void check_index() {
    int count = 0;
    for (int i = 0; i <= 10000; ++i) {
        if (i >= 7 && gcd(i, 30) == 1) {
            ++count;
            assert(PrimeWheelSieve::g(count) == i);
            assert(PrimeWheelSieve::g0(count - 1) == i);
        }
        assert(PrimeWheelSieve::f(i) == count);
        assert(PrimeWheelSieve::f0(i) == count - 1);
    }
    int last = numeric_limits<int>::max();
    assert(PrimeWheelSieve::g(PrimeWheelSieve::f(last)) == last);
}

int main() {
    constexpr int m = numeric_limits<int>::max();
    for (int n : {numeric_limits<int>::min(), -1, 0, 1, 2, 3, 5, 6, 7, 239, 240, 241,
                  249, 250, 251, 252, 10000}) {
        for (int a : {1, 2, 3, 63, 64, 65, 997, m - 1, m}) {
            for (int b : {0, 1, 2, 3, 53, 64, 997, m - 1, m}) check_sampling(n, a, b);
        }
    }
    self_check();
    check_index();
    check_blocks();
}
