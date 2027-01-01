#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../math/convolution/integer_convolution.cpp"

inline void check(const vector<int>& a, const vector<int>& b) {
    auto result = ArbitraryConvolution::convolution_i64(a, b);
    vector<__int128> expected(a.empty() || b.empty() ? 0 : a.size() + b.size() - 1);
    for (size_t i = 0; i < a.size(); ++i) {
        for (size_t j = 0; j < b.size(); ++j) expected[i + j] += (__int128)a[i] * b[j];
    }
    assert(equal(result.begin(), result.end(), expected.begin(), expected.end()));
}

inline void check_unsigned(const vector<unsigned>& a, const vector<unsigned>& b) {
    vector<unsigned long long> expected(a.empty() || b.empty() ? 0 : a.size() + b.size() - 1);
    for (size_t i = 0; i < a.size(); ++i) {
        for (size_t j = 0; j < b.size(); ++j) {
            auto product = 1ULL * a[i] * b[j];
            assert(expected[i + j] <= ULLONG_MAX - product);
            expected[i + j] += product;
        }
    }
    assert(ArbitraryConvolution::convolution_u64(a, b) == expected);
    if (a == b) assert(ArbitraryConvolution::square_u64(a) == expected);
    if (all_of(expected.begin(), expected.end(), [](auto x) { return x < 998244353ULL * 1004535809; })) {
        assert(BoundedConvolution::convolution_u64(a, b) == expected);
        if (a == b) assert(BoundedConvolution::square_u64(a) == expected);
    }
}

inline void check_garner() {
    namespace A = ArbitraryConvolution;
    constexpr unsigned mod = 1U << 31;
    using U = unsigned long long;
    constexpr U p = A::NTT1::MODV, q = A::NTT2::MODV, r = A::NTT3::MODV;
#ifdef __SIZEOF_INT128__
    using Wide = unsigned __int128;
    constexpr int base = min({A::NTT1::max_base, A::NTT2::max_base, A::NTT3::max_base});
    constexpr Wide bound = (Wide(1) << (base - 1)) * (mod - 1) * (mod - 1);
    constexpr Wide product = Wide(p) * q * r;
    static_assert(bound < product);
    const Wide values[] = {0, 1, p - 1, p, p * q - 1, p * q, ULLONG_MAX, bound, product - 1};
#else
    using Wide = U;
    const Wide values[] = {0, 1, p - 1, p, p * q - 1, p * q, ULLONG_MAX};
#endif
    for (Wide x : values) {
        unsigned a = x % p, b = x % q, c = x % r;
        assert(A::internal::combine_mod<mod>(a, b, c) == x % mod);
        assert(A::internal::combine_mod<1>(a, b, c) == 0);
        if (x <= ULLONG_MAX) assert(A::internal::combine_u64(a, b, c) == x);
    }
}

inline void check_bounded(mt19937 &rng) {
    using namespace BoundedConvolution;
    constexpr unsigned p = NTT1::MODV, q = NTT2::MODV;
    vector<unsigned> a(600, 1), b(427, 1);
    a[0] = a.back() = 999999999;
    b[0] = b[425] = 990000000;
    check_unsigned(a, b);
    a.back() = b[425] = 1;
    a[0] = p - 1;
    b[0] = q - 1;
    b[1] = q;
    check_unsigned(a, b);
    for (int n : {32, 33, 127, 128, 129, 256, 257}) {
        for (int m : {n, n + 1, 16 * n - 1, 16 * n, 16 * n + 1}) {
            a.resize(n);
            b.resize(m);
            for (unsigned bound : {29, 1000000}) {
                for (auto &x : a) x = rng() % bound;
                for (auto &x : b) x = rng() % bound;
                check_unsigned(a, b);
                check_unsigned(b, a);
                if (n == m) check_unsigned(a, a);
            }
        }
    }
    a.assign(411, 0);
    b.assign(639, 0);
    check_unsigned(a, b);
    for (int i = 0; i < 128; ++i) {
        a[3 * i] = rng() % 5000 + 1;
        b[5 * i] = rng() % 7000 + 1;
        if (i == 15 || i == 16 || i == 127) check_unsigned(a, b);
    }
    vector<unsigned> point(1 << 21);
    point.back() = UINT_MAX;
    auto scaled = convolution_u64(point, {10000000});
    assert(scaled.size() == point.size() && scaled.back() == UINT_MAX * 10000000ULL);
    assert(count(scaled.begin(), scaled.end(), 0ULL) + 1 == (1 << 21));
}

int main() {
    check_garner();
    check({}, {1});
    check({1}, {});
    check({}, {});
    check({-3, 4}, {5, -6});
    int x = INT_MAX;
    for (int n : {4, 128}) {
        vector<int> a{-x, -x, x, -x}, b{-x, -x, x, x};
        a.resize(n);
        b.resize(n);
        check(a, b);
        a = {INT_MIN, INT_MIN, INT_MIN};
        b = {INT_MAX, INT_MAX, 2};
        a.resize(n);
        b.resize(n);
        check(a, b);
        check(vector<int>(n, INT_MIN), {INT_MIN, INT_MAX});
    }
    mt19937 rng(808);
    check_bounded(rng);
    check_unsigned({}, {});
    check_unsigned({}, {1});
    check_unsigned({998244352}, {1004535809});
    check_unsigned({UINT_MAX}, {UINT_MAX});
    for (int n : {91, 128, 129, 181, 182, 256, 257, 513}) {
        vector<unsigned> a(n), b(n);
        a[0] = a[1] = b[0] = UINT_MAX;
        b[1] = 2;
        check_unsigned(a, b);
        for (auto& v : a) v = rng() % 100000000;
        for (auto& v : b) v = rng() % 100000000;
        check_unsigned(a, b);
        check_unsigned(a, a);
    }
    for (int n : {127, 128, 129}) {
        for (int trial = 0; trial < 50; ++trial) {
            vector<int> a(n), b(64);
            for (auto& v : a) v = uniform_int_distribution<int>(INT_MIN, INT_MAX)(rng);
            for (auto& v : b) v = int(rng() % 200001) - 100000;
            check(a, b);
            check(b, a);
        }
    }
}
