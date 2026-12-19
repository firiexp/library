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
    assert(get_prime(INT_MIN).empty());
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
    assert(sampled.count == (int)all.primes.size());
    assert(sampled.picked == expected);
}

int main() {
    check_sampling(2, INT_MAX, 0);
    check_sampling(3, INT_MAX, 1);
    check_sampling(5, INT_MAX, 2);
    check_sampling(7, INT_MAX, 3);
    for (int n : {0, 1, 7, 239, 240, 241, 10000}) {
        for (int a : {1, 2, 3, 63, 64, 65, 997, INT_MAX - 1, INT_MAX}) {
            for (int b : {0, 1, 2, 3, 53, 64, 997, INT_MAX - 1}) {
                if (b < a) check_sampling(n, a, b);
            }
        }
    }
    self_check();
}
