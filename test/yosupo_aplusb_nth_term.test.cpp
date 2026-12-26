#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <utility>
#include <vector>
using namespace std;

using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../fps/recurrence/nth_term.cpp"

mint slow(vector<mint> p, vector<mint> q, ll n) {
    while (n) {
        vector<mint> numerator((p.size() + q.size()) / 2), denominator(q.size());
        for (int j = 0; j < int(q.size()); ++j) {
            mint coefficient = j & 1 ? -q[j] : q[j];
            for (int i = (n ^ j) & 1; i < int(p.size()); i += 2) {
                numerator[(i + j) / 2] += p[i] * coefficient;
            }
            for (int i = j & 1; i < int(q.size()); i += 2) denominator[(i + j) / 2] += q[i] * coefficient;
        }
        p.swap(numerator);
        q.swap(denominator);
        n >>= 1;
    }
    return p.empty() ? mint(0) : p[0] / q[0];
}

void self_check() {
    auto check = [](const vector<mint> &p, const vector<mint> &q) {
        vector<mint> expected(40);
        const poly numerator(p), denominator(q);
        for (int n = 0; n < int(expected.size()); ++n) {
            mint value = n < int(p.size()) ? p[n] : mint(0);
            for (int j = 1; j <= n && j < int(q.size()); ++j)
                value -= q[j] * expected[n - j];
            expected[n] = value / q[0];
            assert(nth_term(numerator, denominator, n) == expected[n]);
        }
        assert(numerator.v == p && denominator.v == q);
    };
    check({}, {1});
    check({}, {2, -1});
    check({1}, {1});
    check({1}, {2, -1});
    check({2, 4, 6}, {2});
    check({1, 0, 3, 4, 5}, {3, -1});
    assert(nth_term(poly(vector<mint>{1}), poly(vector<mint>{2}), numeric_limits<ll>::max()) == mint(0));
    assert(nth_term(poly(vector<mint>{1}), poly(vector<mint>{2, -2}), numeric_limits<ll>::max()) == mint(2).inv());
    mt19937 rng(8);
    for (int tc = 0; tc < 150; ++tc) {
        vector<mint> p(rng() % 10), q(1 + rng() % 10);
        for (auto &v : p) v = int(rng() % 21) - 10;
        for (auto &v : q) v = int(rng() % 21) - 10;
        q[0] = tc % 3 == 0 ? 1 : 1 + rng() % 100;
        check(p, q);
    }
    for (int k : {2, 4, 8, 16, 32, 64, 128}) {
        for (int i : {k - 1, k, k + 1, k + 2}) for (int j : {k / 2, k, k + 1, k + 2}) {
            poly p(i), q(j);
            for (auto &v : p.v) v = rng() % ntt_mod;
            for (auto &v : q.v) v = rng() % ntt_mod;
            q[0] = 3;
            for (ll n : {k - 1LL, ll(k), k + 1LL, 3LL * k, 1LL << 60, numeric_limits<ll>::max()}) {
                mint expected = slow(p.v, q.v, n);
                assert(nth_term(p, q, n) == expected);
            }
            fill(q.v.begin() + 1, q.v.end(), mint(0));
            q[j / 2] = 6;
            for (ll n : {k + 3LL, numeric_limits<ll>::max()}) {
                mint expected = slow(p.v, q.v, n);
                assert(nth_term(p, q, n) == expected);
            }
        }
    }
    poly p(1 << 17), q(1 << 17);
    for (auto &v : p.v) v = rng() % ntt_mod;
    for (auto &v : q.v) v = rng() % ntt_mod;
    q[0] = 7;
    const auto original_p = p.v, original_q = q.v;
    for (int n : {0, 1, 2, 31, 63, 64, 127}) {
        poly prefix_p = p.pre(n + 1), prefix_q = q.pre(n + 1);
        vector<mint> coefficients(n + 1);
        for (int i = 0; i <= n; ++i) {
            coefficients[i] = prefix_p[i];
            for (int j = 1; j <= i; ++j) coefficients[i] -= prefix_q[j] * coefficients[i - j];
            coefficients[i] /= prefix_q[0];
        }
        mint expected = coefficients[n];
        assert(nth_term(p, q, n) == expected);
        assert(nth_term(prefix_p, prefix_q, n) == expected);
    }
    assert(p.v == original_p && q.v == original_q);
}

int main() {
    self_check();
}
