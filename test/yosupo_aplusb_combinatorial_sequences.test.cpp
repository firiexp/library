#define STANDALONE
#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../math/combinatorics/stirling_first_column.cpp"
#include "../math/combinatorics/stirling_second_column.cpp"
#include "../math/combinatorics/bernoulli_numbers.cpp"
#include "../math/combinatorics/bell_numbers.cpp"

void check_bernoulli(int n) {
    auto b = bernoulli_numbers(n);
    assert(int(b.size()) == n + 1);
    Factorial<> f(n + 1);
    poly left(n + 1), right(n + 1);
    for (int i = 0; i <= n; ++i) {
        if (i > 1 && (i & 1)) assert(b[i] == mint(0));
        left[i] = b[i] * f.inv_fact(i);
        right[i] = f.inv_fact(i + 1);
    }
    auto product = left * right;
    assert(product[0] == mint(1));
    for (int i = 1; i <= n; ++i) assert(product[i] == mint(0));
}

int main() {
    for (int bound : {2, 3, 33, 34, 35, 255, 256, 257, 4096, 4097, 32767, 32768}) {
        check_bernoulli(bound);
    }
    constexpr int n = 192;
    vector<vector<mint>> first(n + 1, vector<mint>(n + 1));
    auto second = first;
    vector<mint> bell(n + 1), bernoulli(n + 1);
    first[0][0] = second[0][0] = bell[0] = bernoulli[0] = 1;
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= i; ++j) {
            first[i][j] = first[i - 1][j - 1] - mint(i - 1) * first[i - 1][j];
            second[i][j] = second[i - 1][j - 1] + mint(j) * second[i - 1][j];
            bell[i] += second[i][j];
        }
        mint binomial = 1;
        for (int j = 0; j < i; ++j) {
            bernoulli[i] -= binomial * bernoulli[j];
            binomial *= mint(i + 1 - j) / mint(j + 1);
        }
        bernoulli[i] /= binomial;
    }
    for (int bound : {0, 1, 16, 31, 32, 63, 64, 127, 128, n}) {
        assert(bernoulli_numbers(bound) == vector<mint>(bernoulli.begin(), bernoulli.begin() + bound + 1));
        assert(bell_numbers(bound) == vector<mint>(bell.begin(), bell.begin() + bound + 1));
        for (int k = 0; k <= bound + 1; ++k) {
            auto a = stirling_first_column(bound, k);
            auto b = stirling_second_column(bound, k);
            assert((int)a.size() == bound + 1 && a.size() == b.size());
            for (int i = 0; i <= bound; ++i) {
                assert(a[i] == (k <= i ? first[i][k] : mint(0)));
                assert(b[i] == (k <= i ? second[i][k] : mint(0)));
            }
        }
    }
}
