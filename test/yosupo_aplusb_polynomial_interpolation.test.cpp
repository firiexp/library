#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/evaluation/polynomial_interpolation.cpp"

mint horner(const vector<mint> &coefficients, mint x) {
    mint result = 0;
    for (int i = (int)coefficients.size() - 1; i >= 0; --i) result = result * x + coefficients[i];
    return result;
}

void self_check() {
    assert(polynomial_interpolation({}, {}).v.empty());
    mt19937 random(64);
    const int sizes[] = {1, 2, 3, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 149, 255, 256, 257, 511, 512, 513};
    for (int tc = 0; tc < 1000; ++tc) {
        int n = tc < int(size(sizes)) ? sizes[tc] : 1 + random() % 149;
        vector<mint> coefficients(n), xs(n), ys(n);
        for (auto &c : coefficients) c = random() % 998244353;
        if (tc % 7 == 0) fill(coefficients.begin(), coefficients.end(), mint(0));
        else if (tc % 5 == 0) fill(coefficients.begin() + n / 2, coefficients.end(), mint(0));
        if (tc % 2 == 0) {
            set<uint> used;
            for (auto &x : xs) {
                uint value;
                do { value = random() % 998244353; } while (!used.insert(value).second);
                x = value;
            }
        } else {
            mint offset = random() % 998244353, step = 1 + random() % 998244352;
            for (int i = 0; i < n; ++i) xs[i] = offset + step * mint(i);
        }
        shuffle(xs.begin(), xs.end(), random);
        for (int i = 0; i < n; ++i) ys[i] = horner(coefficients, xs[i]);
        auto original_xs = xs, original_ys = ys;
        auto result = polynomial_interpolation(xs, ys);
        assert(result.v == coefficients);
        assert(xs == original_xs && ys == original_ys);
        assert(result.multipoint_eval(xs) == ys);

        int count = tc % 9 == 0 ? 0 : random() % 150;
        vector<mint> points(count), expected(count);
        for (int i = 0; i < count; ++i) {
            points[i] = tc % 3 == 0 ? mint(0) : mint(random() % 998244353);
            expected[i] = horner(coefficients, points[i]);
        }
        assert(result.multipoint_eval(points) == expected);
        assert(poly().multipoint_eval(points) == vector<mint>(count));
    }
    for (int n : {0, 1, 15, 16, 17, 63, 64, 65, 257, 1025}) {
        poly f(n);
        for (auto &c : f.v) c = random() % ntt_mod;
        for (int m : {0, 1, 3, 15, 16, 17, 63, 64, 65, 129, 513}) {
            vector<mint> xs(m), expected(m);
            for (int i = 0; i < m; ++i) {
                xs[i] = i % 7;
                expected[i] = horner(f.v, xs[i]);
            }
            auto original_f = f.v, original_xs = xs;
            assert(f.multipoint_eval(xs) == expected);
            assert(f.v == original_f && xs == original_xs);
        }
    }
    for (int n : {0, 1, 15, 16, 17, 31, 32, 33, 63, 64, 65}) {
        poly f(n);
        for (auto &c : f.v) c = random() % ntt_mod;
        vector<mint> xs(131073), expected(xs.size());
        for (int i = 0; i < (int)xs.size(); ++i) {
            xs[i] = i % 257;
            expected[i] = horner(f.v, xs[i]);
        }
        assert(f.multipoint_eval(xs) == expected);
    }
}

int main() {
    self_check();
}
