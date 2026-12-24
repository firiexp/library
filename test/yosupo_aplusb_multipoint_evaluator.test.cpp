#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../fps/evaluation/multipoint_evaluation.cpp"

int main() {
    mt19937 rng(261);
    for (int m : {0, 1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33, 47, 48, 49, 63, 64, 65, 129, 257}) {
        vector<mint> xs(m);
        for (int i = 0; i < m; ++i) xs[i] = i + 7;
        shuffle(xs.begin(), xs.end(), rng);
        auto original_xs = xs;
        const MultipointEvaluator evaluator(xs);
        fill(xs.begin(), xs.end(), mint(0));
        vector<mint> saved_values, original_values;
        poly saved_polynomial, original_polynomial;
        for (int rep = 0; rep < 30; ++rep) {
            int k = rep % 3 == 0 ? m : rng() % (2 * m + 100);
            poly f(k);
            for (auto &c : f.v) c = rng() % ntt_mod;
            if (rep % 5 == 0) fill(f.v.begin(), f.v.end(), mint(0));
            auto original_f = f.v;
            vector<mint> expected(m);
            for (int i = 0; i < m; ++i) expected[i] = f.eval(original_xs[i]);
            assert(evaluator.eval(f) == expected);
            assert(f.v == original_f);
            if (k == m) {
                auto original_expected = expected;
                auto restored = evaluator.interpolate(expected);
                assert(restored.v == original_f);
                assert(expected == original_expected);
                assert(evaluator.eval(restored) == expected);
                if (rep == 0) {
                    saved_values = original_values = expected;
                    saved_polynomial = original_polynomial = restored;
                }
            }
            assert(saved_values == original_values);
            assert(saved_polynomial.v == original_polynomial.v);
        }
    }
    for (int m : {1, 17, 65, 513}) {
        vector<mint> xs(m);
        for (int i = 0; i < m; ++i) xs[i] = i % 7;
        const MultipointEvaluator evaluator(xs);
        for (int k : {0, 1, 16, 17, 31, 32, 33, 64, 65, 257, 1025}) {
            poly f(k);
            for (auto &c : f.v) c = rng() % ntt_mod;
            vector<mint> expected(m);
            for (int i = 0; i < m; ++i) expected[i] = f.eval(xs[i]);
            assert(evaluator.eval(f) == expected);
        }
    }
    for (int m : {1023, 1024, 1025, 1072, 1073, 2049}) {
        vector<mint> xs(m), repeated(m);
        iota(xs.begin(), xs.end(), mint(0));
        shuffle(xs.begin(), xs.end(), rng);
        for (int i = 0; i < m; ++i) repeated[i] = xs[i].val % 13;
        MultipointEvaluator evaluator(xs), duplicates(repeated);
        vector<mint> zeros(m);
        assert(evaluator.interpolate(zeros).v == zeros);
        assert(evaluator.eval(poly(zeros)) == zeros);
        for (int k : {m - 1, 2 * m + 1, 16, 32, 33, m, 1024, m + 1}) {
            poly f(k);
            for (mint &c : f.v) c = rng() % ntt_mod;
            if (k == m) f[k - 1] = 0;
            vector<mint> ys(m), repeated_ys(13);
            for (int i = 0; i < m; ++i) ys[i] = f.eval(xs[i]);
            for (int i = 0; i < 13; ++i) repeated_ys[i] = f.eval(i);
            assert(evaluator.eval(f) == ys);
            auto values = duplicates.eval(f);
            for (int i = 0; i < m; ++i) assert(values[i] == repeated_ys[repeated[i].val]);
            if (k <= m) {
                f.v.resize(m);
                assert(evaluator.interpolate(ys).v == f.v);
            }
        }
    }
    auto temporary = []() {
        return MultipointEvaluator(vector<mint>{2, 3});
    }();
    assert(temporary.interpolate({5, 7}).v == vector<mint>({1, 2}));
    for (int m : {0, 1, 16, 17, 64, 65, 257}) {
        vector<mint> xs(m);
        for (int i = 0; i < m; ++i) xs[i] = i + 1;
        poly f(m);
        for (auto &c : f.v) c = rng() % ntt_mod;
        vector<mint> ys(m);
        for (int i = 0; i < m; ++i) ys[i] = f.eval(xs[i]);
        MultipointEvaluator early(xs), late(xs);
        assert(early.interpolate(ys).v == f.v);
        for (int k : {0, 1, 16}) {
            poly low(k);
            for (auto &c : low.v) c = rng() % ntt_mod;
            assert(late.eval(low) == early.eval(low));
        }
        auto copied = late;
        assert(late.interpolate(ys).v == f.v);
        assert(copied.eval(f) == ys);
        assert(copied.interpolate(ys).v == f.v);
        auto ready = copied;
        if (m) {
            ys[0] += 1;
            assert(ready.eval(ready.interpolate(ys)) == ys);
            ys[0] -= 1;
            assert(copied.interpolate(ys).v == f.v);
        }
        assert(late.eval(f) == early.eval(f));
        assert(late.interpolate(ys).v == f.v);
    }
}
