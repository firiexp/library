#define STANDALONE

#include <cassert>
#include <climits>
#include <cmath>
#include <vector>
using ll = long long;

using namespace std;
#include "../math/prime/counting_primes.cpp"

void check_roots(ll x) {
    ll s = counting_primes_internal::isqrt(x);
    ll c = counting_primes_internal::icbrt(x);
    ll q = counting_primes_internal::iroot4(x);
    auto square = [](ll a) { return (__int128)a * a; };
    assert(square(s) <= x && x < square(s + 1));
    assert(square(c) * c <= x && x < square(c + 1) * (c + 1));
    assert(square(q) * square(q) <= x && x < square(q + 1) * square(q + 1));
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
    vector<bool> prime(sieve_limit + 51, true);
    prime[0] = prime[1] = false;
    for (int p = 2; p * p < (int)prime.size(); ++p) {
        if (prime[p]) {
            for (int m = p * p; m < (int)prime.size(); m += p) prime[m] = false;
        }
    }
    int count = 0;
    for (int n = 0; n < (int)prime.size(); ++n) {
        count += prime[n];
        if (n <= 100 || n >= sieve_limit - 50) assert(counting_primes(n) == count);
    }
    assert(counting_primes(100000000000LL) == 4118054813LL);
    assert(counting_primes(25000010000000LL) == 838538363736LL);
}
