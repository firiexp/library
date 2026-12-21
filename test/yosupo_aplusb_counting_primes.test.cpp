#define STANDALONE

#include <algorithm>
#include <bitset>
#include <cassert>
#include <climits>
#include <cmath>
#include <limits>
#include <vector>
using ll = long long;

using namespace std;
#include "../math/prime/counting_primes.cpp"

void check_roots(ll x) {
    ll s = counting_primes_internal::isqrt(x);
    ll c = counting_primes_internal::icbrt(x);
    ll q = counting_primes_internal::iroot4(x);
    auto valid = [x](ll base, int power) {
        if (base == 0) return true;
        ll quotient = x;
        while (power--) quotient /= base;
        return quotient > 0;
    };
    assert(valid(s, 2) && !valid(s + 1, 2));
    assert(valid(c, 3) && !valid(c + 1, 3));
    assert(valid(q, 4) && !valid(q + 1, 4));
}

int main() {
    for (ll n : {LLONG_MIN, -1LL, 0LL, 1LL}) assert(counting_primes(n) == 0);
    for (ll r : {1LL, 2LL, 17LL, 256LL, 5000000LL, 3037000499LL}) {
        for (ll x = r * r - 1; x <= r * r + 1; ++x) check_roots(x);
    }
    for (ll x : {8LL, 27LL, 65536LL, 2097151LL * 2097151 * 2097151}) {
        for (ll d : {-1, 0, 1}) check_roots(x + d);
    }
    check_roots(LLONG_MAX);

    const int sieve_limit = 5000000;
    vector<bool> prime(3 * sieve_limit + 1, true);
    prime[0] = prime[1] = false;
    for (int p = 2; p * p < (int)prime.size(); ++p) {
        if (prime[p]) {
            for (int m = p * p; m < (int)prime.size(); m += p) prime[m] = false;
        }
    }
    vector<bool> check(prime.size());
    for (int r = 2; r <= (int)prime.size() / r; ++r) {
        for (ll x = 1LL * r * r; x + 1 < (int)prime.size(); x *= r) {
            if (x <= sieve_limit) continue;
            for (int d : {-1, 0, 1}) check[x + d] = true;
        }
    }
    int count = 0;
    for (int n = 0; n < (int)prime.size(); ++n) {
        count += prime[n];
        if (n <= sieve_limit + 50 || n % 997 == 0 || check[n]) {
            ll actual = counting_primes(n);
            assert(actual == count);
        }
    }
    const auto &table = counting_primes_internal::table;
    const ll limit = counting_primes_internal::LIMIT;
    for (int i = 0; i < (int)table.primes.size(); ++i) {
        int p = table.primes[i];
        ll multiple = (limit / p - 1) * p;
        for (int d : {-1, 0, 1}) {
            ll x = multiple + d;
            assert(table.quotient(x, i) == x / p);
        }
    }
    assert(counting_primes(100000000000LL) == 4118054813LL);
    assert(counting_primes(146300000000LL) == 5931586178LL);
    assert(counting_primes(146200000000LL) == 5927697430LL);
    assert(counting_primes(1000000000) == 50847534);
    assert(counting_primes(1000000000000LL) == 37607912018LL);
    assert(counting_primes(25000010000000LL) == 838538363736LL);
}
