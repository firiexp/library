#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../math/convolution/integer_convolution.cpp"

void check(const vector<int>& a, const vector<int>& b) {
    auto result = ArbitraryConvolution::convolution_i64(a, b);
    vector<__int128> expected(a.empty() || b.empty() ? 0 : a.size() + b.size() - 1);
    for (size_t i = 0; i < a.size(); ++i) {
        for (size_t j = 0; j < b.size(); ++j) expected[i + j] += (__int128)a[i] * b[j];
    }
    assert(equal(result.begin(), result.end(), expected.begin(), expected.end()));
}

int main() {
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
