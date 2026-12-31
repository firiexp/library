#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/core/product_polynomials.cpp"

inline void check(const vector<poly>& factors) {
    vector<mint> expected{1};
    for (const auto& factor : factors) {
        if (expected.empty() || factor.v.empty()) {
            expected.clear();
            continue;
        }
        vector<mint> next(expected.size() + factor.size() - 1);
        for (int i = 0; i < (int)expected.size(); ++i) {
            for (int j = 0; j < factor.size(); ++j) next[i + j] += expected[i] * factor[j];
        }
        expected = std::move(next);
    }
    while (!expected.empty() && expected.back() == mint(0)) expected.pop_back();
    auto original = factors;
    assert(product_polynomials(factors).v == expected);
    for (int i = 0; i < (int)factors.size(); ++i) assert(factors[i].v == original[i].v);
    reverse(original.begin(), original.end());
    assert(product_polynomials(std::move(original)).v == expected);
}

inline void check_truncated(const vector<poly>& factors, int limit) {
    vector<mint> expected(limit);
    if (limit) expected[0] = 1;
    for (const auto& factor : factors) {
        vector<mint> next(limit);
        for (int i = 0; i < limit; ++i) {
            for (int j = 0; j < factor.size() && i + j < limit; ++j) {
                next[i + j] += expected[i] * factor[j];
            }
        }
        expected = std::move(next);
    }
    while (!expected.empty() && expected.back() == mint(0)) expected.pop_back();
    auto original = factors;
    assert(product_polynomials(factors, limit).v == expected);
    for (int i = 0; i < (int)factors.size(); ++i) assert(factors[i].v == original[i].v);
    reverse(original.begin(), original.end());
    assert(product_polynomials(std::move(original), limit).v == expected);
}

inline void check_large(vector<poly> factors) {
    int degree = 0;
    for (const auto &f : factors) degree += f.size() - 1;
    auto result = product_polynomials(factors);
    assert(result.size() == degree + 1);
    for (int x : {0, 1, -1, 3, 719, 998244351}) {
        auto eval = [&](const poly &a) {
            mint v = 0;
            for (int i = a.size() - 1; i >= 0; --i) v = v * x + a[i];
            return v;
        };
        mint expected = 1;
        for (const auto &f : factors) expected *= eval(f);
        assert(eval(result) == expected);
    }
}

int main() {
    for (int limit : {0, 1, 2, 3, 4, 5, 16, 63, 64, 65, 127, 128, 129}) {
        check_truncated({}, limit);
        check_truncated({poly()}, limit);
        check_truncated({poly(vector<mint>{0, 0, 0})}, limit);
        check_truncated({poly(vector<mint>{2}), poly(vector<mint>{3})}, limit);
        check_truncated({poly(vector<mint>{0, 2}), poly(vector<mint>{0, 0, 3})}, limit);
        check_truncated({poly(vector<mint>{1, 1}), poly(vector<mint>{1, -1})}, limit);
        check_truncated(vector<poly>(128, poly(vector<mint>{1, 2, 3})), limit);
        check_truncated({poly(vector<mint>(1025, mint(3))), poly(vector<mint>{0, 0, 4, 5})}, limit);
    }
    vector<mint> high_degree((1 << 23) + 1);
    high_degree[0] = 2;
    high_degree.back() = 3;
    assert(product_polynomials({poly(std::move(high_degree))}, 2).v == vector<mint>{2});
    check({});
    check({poly()});
    check({poly(vector<mint>{0, 0, 0})});
    check({poly(vector<mint>{1, 2, 0, 0})});
    check({poly(vector<mint>{3}), poly(vector<mint>{5}), poly(vector<mint>{7})});
    check({poly(vector<mint>{3}), poly(), poly(vector<mint>{1, 2})});
    check({poly(vector<mint>{0, 0, 3, 0, 0})});
    check({poly(vector<mint>{0, 2}), poly(vector<mint>{0, 0, 3}), poly(vector<mint>{5})});
    check({poly(vector<mint>{0, 2, 3}), poly(vector<mint>{0, 0, 4, 5})});
    check({poly(vector<mint>{0, 0, 3}), poly(vector<mint>{0, 0})});
    vector<poly> shifted;
    for (int degree : {1, 63, 64, 65, 127, 1024}) {
        vector<mint> coefficients(degree + 3);
        coefficients[degree] = degree;
        coefficients[degree + 1] = degree + 1;
        shifted.emplace_back(std::move(coefficients));
    }
    check(shifted);
    check(vector<poly>(1000, poly(vector<mint>{2})));
    vector<poly> linear(128, poly(vector<mint>{1, 1}));
    check(linear);
    linear.insert(linear.begin(), poly(vector<mint>(1025, mint(3))));
    linear.emplace_back(vector<mint>(257, mint(5)));
    check(linear);
    vector<poly> mixed;
    for (int degree : {8, 1, 31, 1, 2, 3, 64, 4, 5, 16, 1, 2, 1, 3, 511}) {
        poly factor(degree + 1);
        factor[0] = 1;
        factor[degree] = degree;
        mixed.push_back(std::move(factor));
    }
    check(mixed);
    for (int limit : {2, 3, 5, 9, 17, 32, 33, 64, 65}) check_truncated(mixed, limit);
    for (int len : {16, 17, 18}) {
        vector<poly> boundary(2, poly(vector<mint>(len, -1)));
        check(boundary);
        check_truncated(boundary, 17);
        check_truncated(boundary, 32);
    }
    mt19937 rng(355);
    for (int d : {7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129}) {
        vector<poly> blocks(7, poly(d + 1));
        for (auto &a : blocks) {
            for (auto &x : a) x = rng();
            a.v.back() = -1;
        }
        check(blocks);
        for (int limit : {d, d + 1, 2 * d, 2 * d + 1, 4 * d + 1})
            check_truncated(blocks, limit);
    }
    for (int n : {1023, 1024, 1025}) {
        vector<poly> blocks(n, poly(65));
        for (auto &a : blocks) {
            for (auto &x : a) x = rng();
            a.v.front() = a.v.back() = -1;
        }
        check_large(std::move(blocks));
    }
    poly sparse(257);
    sparse[0] = 1;
    sparse[256] = -1;
    vector<poly> powers(256, sparse);
    vector<mint> binomial(257);
    binomial[0] = 1;
    for (int i = 1; i <= 256; ++i)
        for (int j = i; j > 0; --j) binomial[j] -= binomial[j - 1];
    for (int limit : {32769, 65536, 65537}) {
        vector<mint> expected((limit - 1) / 256 * 256 + 1);
        for (int j = 0; j * 256 < limit; ++j) expected[j * 256] = binomial[j];
        assert(product_polynomials(powers, limit).v == expected);
    }
    vector<poly> cancellation(512, poly({1, -1}));
    cancellation.emplace_back(vector<mint>(513, mint(1)));
    check_truncated(cancellation, 257);
    cancellation.back() = poly();
    check(cancellation);
    for (int trial = 0; trial < 600; ++trial) {
        vector<poly> factors(rng() % 16);
        for (auto& factor : factors) {
            factor.v.resize(trial % 5 ? 1 + rng() % 20 : rng() % 8);
            for (auto& x : factor.v) x = int(rng() % 15) - 7;
            if (!factor.v.empty() && trial % 7 == 0) factor.v.back() = 0;
            if (!factor.v.empty() && trial % 3 == 0) {
                int zeros = rng() % (factor.size() + 1);
                fill(factor.v.begin(), factor.v.begin() + zeros, mint(0));
            }
        }
        check(factors);
        check_truncated(factors, rng() % 80);
    }
}
