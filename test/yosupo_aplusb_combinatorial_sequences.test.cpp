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

int main() {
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
