#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/prime/segmented_sieve.cpp"

inline void check_interval(long long l, long long r) {
    vector<vector<long long>> expected(r - l);
    vector<long long> values(r - l), primes;
    iota(values.begin(), values.end(), l);
    for (long long d = 2; d * d < r; ++d) {
        for (long long i = (d - l % d) % d; i < r - l; i += d) {
            while (values[i] >= d && values[i] % d == 0) {
                expected[i].push_back(d);
                values[i] /= d;
            }
        }
    }
    for (long long i = 0; i < r - l; ++i) {
        if (values[i] > 1) expected[i].push_back(values[i]);
        if (expected[i].size() == 1) primes.push_back(l + i);
    }
    assert(segmented_prime_factors(l, r) == expected);
    assert(segmented_primes(l, r) == primes);
}

inline void check_dense() {
    constexpr int n = 1400000;
    vector<int> least(n);
    vector<long long> expected;
    for (int i = 2; i < n; ++i) if (!least[i]) {
        expected.push_back(i);
        for (int j = i; j < n; j += i) if (!least[j]) least[j] = i;
    }
    auto verify = [&](int l, int r) {
        auto it = lower_bound(expected.begin(), expected.end(), l);
        auto end = lower_bound(it, expected.end(), r);
        auto primes = segmented_primes(l, r);
        assert(equal(primes.begin(), primes.end(), it, end));
    };
    verify(0, n);
    for (int l : {0, 1, 2, 7, 13, 15, 210, 30029, 30031, 200003}) {
        for (int w : {63, 64, 65, 126, 127, 128, 129, 262143, 262144, 262145, 524289})
            verify(l, l + w);
    }
    mt19937 gen(3331);
    for (int i = 0; i < 300; ++i) {
        int l = int(gen() % (n - 2000)), w = int(gen() % 2000);
        verify(l, l + w);
    }
    for (int l : {0, 1, 2, 18, 8191, 8192, 65535, 999997}) {
        auto lists = segmented_prime_factors(l, l + 32769);
        assert(lists.size() == 32769);
        for (int i = 0; i < 32769; ++i) {
            int x = l + i;
            for (long long p : lists[i]) {
                assert(x > 1 && least[x] == p);
                x /= int(p);
            }
            assert(x <= 1);
        }
    }
}

inline void check_limits() {
    constexpr long long bound = 1LL << 62;
    assert(segmented_primes(bound, bound).empty());
    assert(segmented_prime_factors(bound, bound).empty());
    assert(segmented_primes(bound - 2, bound - 1).empty());
    assert(segmented_sieve_detail::limit(0) == 0);
    assert(segmented_sieve_detail::limit(bound) == numeric_limits<int>::max());
    for (long long p : {2LL, 3LL, 8191LL, 999983LL, 1000000000LL, 2147483647LL}) {
        assert(segmented_sieve_detail::limit(p * p) == p - 1);
        assert(segmented_sieve_detail::limit(p * p + 1) == p);
        assert(segmented_sieve_detail::limit(p * p + 2 * p + 1) == p);
    }
}

int main() {
    check_dense();
    check_limits();
    for (int l = 0; l <= 32; ++l) {
        for (int r = l; r <= 32; ++r) check_interval(l, r);
    }
    check_interval(0, 513);
    constexpr long long square = 999983LL * 999983;
    check_interval(square - 1, square);
    check_interval(square, square + 1);
    constexpr long long trillion = 1000000000000LL;
    check_interval(trillion, trillion + 20000);
    check_interval(100 * trillion - 64, 100 * trillion);
}
