#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/core/ntt.cpp"

void check_sum_difference(const poly &f, const poly &g) {
    auto original_f = f.v, original_g = g.v;
    vector<mint> sum(max(f.size(), g.size())), difference(sum.size());
    for (int i = 0; i < (int)sum.size(); ++i) {
        mint a = i < f.size() ? f[i] : mint(0);
        mint b = i < g.size() ? g[i] : mint(0);
        sum[i] = a + b;
        difference[i] = a - b;
    }
    assert((f + g).v == sum);
    assert((f - g).v == difference);
    assert(f.v == original_f && g.v == original_g);
    for (mint scalar : {mint(0), mint(1), mint(ntt_mod - 1)}) {
        auto expected = f.v;
        if (expected.empty()) expected.resize(1);
        expected[0] += scalar;
        assert((f + scalar).v == expected);
        assert(f.v == original_f);
    }
    if (f.size()) {
        auto expected = f.v;
        expected[0] += f[0];
        assert((f + f[0]).v == expected);
        assert(f.v == original_f);
    }
}

void check_scalars(const poly &f) {
    for (mint c : {mint(0), mint(1), mint(-1), mint(7)}) {
        auto difference = f.v, scaled = f.v, negated = f.v;
        if (difference.empty()) difference.resize(1);
        difference[0] -= c;
        for (auto &x : scaled) x *= c;
        for (auto &x : negated) x = -x;
        assert((f - c).v == difference && (-f).v == negated);
        assert((f * c).v == scaled && (c * f).v == scaled);
        poly g = f;
        g -= c;
        assert(g.v == difference);
        g = f;
        g *= c;
        assert(g.v == scaled);
    }
}

void check_cut() {
    static_assert(is_same_v<decltype(declval<poly&>().cut(1)), poly&>);
    static_assert(is_same_v<decltype(declval<poly>().cut(1)), poly>);
    poly f(vector<mint>{2, 3, 0});
    f *= f[0];
    assert((f.v == vector<mint>{4, 6, 0}));
    const poly padded = f.pre(5);
    assert((padded.v == vector<mint>{4, 6, 0, 0, 0}));
    assert(f.pre(1).v == vector<mint>{4});
    assert(&f.cut(5) == &f && f.size() == 3);
    f.cut(2) -= 1;
    assert((f.v == vector<mint>{3, 6}));
    const auto *storage = f.v.data();
    const auto &result = std::move(f).cut(1);
    assert(result.v.data() == storage && result.v == vector<mint>{3});
    assert((result * 2 - 1).cut(0).v.empty());
}

void self_check() {
    mt19937 random(21);
    const int sizes[] = {0, 1, 2, 16, 17, 48, 49, 64, 65, 4096};
    for (int n : sizes) {
        poly f(n);
        for (auto &x : f.v) x = random() % ntt_mod;
        check_scalars(f);
        check_sum_difference(f, f);
        for (int m : sizes) {
            poly g(m);
            for (auto &x : g.v) x = random() % ntt_mod;
            check_sum_difference(f, g);
        }
    }
}

int main() {
    check_cut();
    poly a = {1, 2, 3, 4}, b = {1, 1};
    assert((a / b).v == a.divmod(b).first.v && (a % b).v == a.divmod(b).second.v);
    poly q = a, r = a;
    q /= b;
    r %= b;
    assert(q.v == (a / b).v && r.v == (a % b).v);
    mint total = 0;
    for (mint x : a) total += x;
    assert(total == 10);
    for (mint &x : a) x += 1;
    assert((a.v == vector<mint>{2, 3, 4, 5}));
    self_check();
}
