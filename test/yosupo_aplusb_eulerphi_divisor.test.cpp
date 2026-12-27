#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <vector>
using namespace std;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/multiplicative/eulerphi.cpp"
#include "../math/prime/divisor.cpp"
#include "../math/prime/primefactor_ll.cpp"

void check_phi() {
    static_assert(is_same_v<decltype(eulerphi(1)), int>);
    static_assert(is_same_v<decltype(eulerphi(1LL)), long long>);
    assert(eulerphi_from_factors(vector<int>{}) == 1);
    for (int n = 1; n <= 2000; ++n) {
        int expected = 0;
        for (int x = 1; x <= n; ++x) expected += gcd(x, n) == 1;
        auto factors = prime_factor(n);
        assert(eulerphi_from_factors(factors) == expected);
        assert(eulerphi(n) == expected);
        assert(eulerphi(static_cast<long long>(n)) == expected);
    }
    for (unsigned p : {65519U, 65521U, 65537U, 65539U, 999983U}) {
        assert(eulerphi(1ULL * p * p) == 1ULL * p * (p - 1));
    }
    assert(eulerphi(static_cast<unsigned char>(255)) == 128);
    assert(eulerphi(static_cast<unsigned short>(65535)) == 32768);
    assert(eulerphi(4294967291U) == 4294967290U);
    assert(eulerphi(~0U) == 2147483648U);
    assert(eulerphi(~0ULL) == 9208981628670443520ULL);
#ifdef __SIZEOF_INT128__
    using U = unsigned __int128;
    U power = U(1) << 122;
    assert(eulerphi(power) == (power >> 1));
    assert(eulerphi(15 * power) == 4 * power);
#endif
    assert(eulerphi(1000000000000LL) == 400000000000LL);
    assert(eulerphi(1000000000039LL) == 1000000000038LL);
    assert(eulerphi(1000003LL * 1000003) == 1000003LL * 1000002);
    assert(eulerphi(1LL << 62) == (1LL << 61));
    assert(eulerphi(numeric_limits<long long>::max()) == 7713001620195508224LL);
    vector<pair<long long, long long>> cases{
        {1, 1}, {2, 1}, {1000000007, 1000000006},
        {1000000000000LL, 400000000000LL},
        {1LL << 62, 1LL << 61},
        {4052555153018976267LL, 2701703435345984178LL},
        {1000000007LL * 1000000009LL, 1000000006LL * 1000000008LL},
        {numeric_limits<long long>::max(), 7713001620195508224LL}
    };
    for (auto [n, expected] : cases) {
        assert(eulerphi_from_factors(prime_factor(n)) == expected);
        assert(eulerphi_from_factors(prime_factor(static_cast<ull>(n))) == static_cast<ull>(expected));
    }
    assert(eulerphi_from_factors(vector<ull>(63, 2)) == (1ULL << 62));
    assert(eulerphi_from_factors(vector<ull>{3, 5, 17, 257, 641, 65537, 6700417})
           == 9208981628670443520ULL);
    struct UnboundedInt {
        long long v;
        UnboundedInt(long long x = 0) : v(x) {}
        bool operator>(const UnboundedInt &o) const { return v > o.v; }
        bool operator>=(const UnboundedInt &o) const { return v >= o.v; }
        bool operator==(const UnboundedInt &o) const { return v == o.v; }
        UnboundedInt operator-(const UnboundedInt &o) const { return v - o.v; }
        UnboundedInt &operator*=(const UnboundedInt &o) { v *= o.v; return *this; }
    };
    assert(eulerphi_from_factors(vector<UnboundedInt>{2, 2, 3, 5}) == UnboundedInt(16));
}

void self_check() {
    assert(divisor(0).empty());
    assert((divisor(1000000000039LL) == vector<long long>{1, 1000000000039LL}));
    vector<long long> square_divisors;
    long long two = 1;
    for (int i = 0; i <= 12; ++i, two *= 2) {
        long long five = 1;
        for (int j = 0; j <= 12; ++j, five *= 5) square_divisors.push_back(two * five);
    }
    sort(square_divisors.begin(), square_divisors.end());
    assert(divisor(1000000000000LL) == square_divisors);
    vector<bool> composite(46341);
    vector<int> primes;
    for (int p = 2; p <= 46340; ++p) {
        if (composite[p]) continue;
        primes.push_back(p);
        for (int k = p + p; k <= 46340; k += p) composite[k] = true;
    }
    vector<int> cases;
    for (int n = 1; n <= 10000; ++n) cases.push_back(n);
    for (int n : {46340 * 46340 - 1, 46340 * 46340, 46340 * 46340 + 1,
                  1000000007, 1 << 30, numeric_limits<int>::max() - 1, numeric_limits<int>::max()}) cases.push_back(n);
    mt19937 rng(71);
    for (int i = 0; i < 64; ++i) cases.push_back(numeric_limits<int>::max() - int(rng() % 100000));
    for (int n : cases) {
        int remaining = n;
        vector<pair<int, int>> factors;
        for (int p : primes) {
            if (1LL * p * p > remaining) break;
            if (remaining % p != 0) continue;
            int exponent = 0;
            do {
                remaining /= p;
                ++exponent;
            } while (remaining % p == 0);
            factors.emplace_back(p, exponent);
        }
        if (remaining > 1) factors.emplace_back(remaining, 1);

        vector<int> flat_factors;
        for (auto [p, exponent] : factors) flat_factors.insert(flat_factors.end(), exponent, p);
        assert(eulerphi_from_factors(flat_factors) == eulerphi(n));

        vector<int> expected_divisors{1};
        for (auto [p, exponent] : factors) {
            int size = expected_divisors.size();
            long long power = 1;
            for (int e = 1; e <= exponent; ++e) {
                power *= p;
                for (int i = 0; i < size; ++i) {
                    expected_divisors.push_back(expected_divisors[i] * power);
                }
            }
        }
        sort(expected_divisors.begin(), expected_divisors.end());
        assert(divisor(n) == expected_divisors);
        auto wide_divisors = divisor(static_cast<long long>(n));
        assert(vector<long long>(expected_divisors.begin(), expected_divisors.end()) == wide_divisors);

        long long expected_phi = 0;
        for (int mask = 0; mask < (1 << factors.size()); ++mask) {
            long long product = 1;
            int sign = 1;
            for (int i = 0; i < (int)factors.size(); ++i) {
                if ((mask >> i) & 1) {
                    product *= factors[i].first;
                    sign = -sign;
                }
            }
            expected_phi += sign * (n / product);
        }
        assert(eulerphi(n) == expected_phi);
    }
}

int main() {
    self_check();
    check_phi();
}
