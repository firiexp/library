#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../math/convolution/multivariate_convolution.cpp"

vector<mint> naive(const vector<int>& shape, const vector<mint>& a, const vector<mint>& b) {
    int n = a.size(), k = shape.size();
    vector<vector<int>> coord(n, vector<int>(k));
    for (int i = 0; i < n; ++i) {
        int q = i;
        for (int d = 0; d < k; ++d) {
            coord[i][d] = q % shape[d];
            q /= shape[d];
        }
    }
    vector<mint> result(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int index = 0;
            for (int d = k - 1; d >= 0; --d) {
                int sum = coord[i][d] + coord[j][d];
                if (sum >= shape[d]) {
                    index = -1;
                    break;
                }
                index = index * shape[d] + sum;
            }
            if (index >= 0) result[index] += a[i] * b[j];
        }
    }
    return result;
}

void check_monomials(const vector<int>& shape, int i, int j, int expected_index) {
    int n = accumulate(shape.begin(), shape.end(), 1, multiplies<int>());
    vector<mint> a(n), b(n), expected(n);
    a[i] = b[j] = 1;
    if (expected_index >= 0) expected[expected_index] = 1;
    assert(naive(shape, a, b) == expected);
    assert(multivariate_convolution(shape, a, b) == expected);
}

int main() {
    check_monomials({3, 2}, 2, 1, -1);
    check_monomials({3, 2}, 2, 3, 5);
    check_monomials({3, 2}, 3, 3, -1);
    check_monomials({2, 3, 4, 2}, 23, 1, -1);
    check_monomials({2, 3, 4, 2}, 47, 47, -1);

    mt19937 rng(571);
    auto check = [&](const vector<int>& shape) {
        int n = accumulate(shape.begin(), shape.end(), 1, multiplies<int>());
        vector<mint> a(n), b(n);
        for (auto& x : a) x = rng();
        for (auto& x : b) x = rng();
        assert(multivariate_convolution(shape, a, b) == naive(shape, a, b));
    };
    check({});
    check({1, 1, 1});
    check({13});
    check({1, 3, 1, 5, 1});
    for (int trial = 0; trial < 200; ++trial) {
        vector<int> shape(rng() % 5);
        for (int& radix : shape) radix = 1 + rng() % 4;
        check(shape);
    }
}
