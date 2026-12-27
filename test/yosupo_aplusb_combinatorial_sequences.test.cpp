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
#include "../math/combinatorics/factorial.cpp"
#include "../fps/internal/poly.cpp"

inline void check_bernoulli(int n) {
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

inline void check_bell() {
    constexpr int n = 4353;
    vector<mint> row(n + 1), bell(n + 1);
    row[0] = bell[0] = 1;
    for (int i = 1; i <= n; ++i) {
        for (int j = 0; j < i; ++j) bell[i] += row[j] * bell[j];
        for (int j = i; j > 0; --j) row[j] += row[j - 1];
    }
    for (int m : {64, 65, 511, 512, 513, 1087, 1088, 1089, 2047, 2048, 2049,
                  4095, 4096, 4097, 4351, 4352, 4353}) {
        auto answer = bell_numbers(m);
        assert(int(answer.size()) == m + 1 && equal(answer.begin(), answer.end(), bell.begin()));
    }
}

inline void check_first_column() {
    constexpr int n = 4097;
    const vector<int> keys{0, 1, 2, 3, 4, 5, 8, 11, 12, 13, 23, 24, 25, 26, 32, 63, 127, 255,
                           1025, 1921, 1922, 1923, 2048, 2049, 2050, 3072, 3073, 3074, 4033, 4034,
                           4096, 4097, 4098, numeric_limits<int>::max()};
    vector<vector<mint>> columns;
    for (int k : keys) columns.push_back(stirling_first_column(n, k));
    vector<mint> row(n + 1);
    row[0] = 1;
    for (int i = 0; i <= n; ++i) {
        for (int j = 0; j < int(keys.size()); ++j) {
            assert(columns[j][i] == (keys[j] <= i ? row[keys[j]] : mint(0)));
        }
        for (int j = min(n, i + 1); j; --j) row[j] = row[j - 1] - mint(i) * row[j];
        row[0] = 0;
    }
    constexpr int high = 1 << 22;
    auto diagonal = stirling_first_column(high, high);
    assert(int(diagonal.size()) == high + 1 && diagonal.back() == mint(1));
    for (int i = 0; i < high; ++i) assert(diagonal[i] == mint(0));
}

inline void check_second_column() {
    constexpr int n = 4097;
    const vector<int> keys{0, 1, 2, 3, 4, 7, 9, 12, 13, 31, 32, 33, 47, 48, 49, 63, 64, 65,
                           95, 96, 97, 127, 128, 129, 255, 256, 257, 1023, 1024, 1025, 2047,
                           2048, 2049, 2050, 3072, 3073, 3074, 4032, 4033, 4034, 4065, 4096, 4097};
    vector<mint> row(n + 1);
    vector<vector<mint>> columns;
    for (int k : keys) columns.push_back(stirling_second_column(n, k));
    row[0] = 1;
    for (int i = 0; i <= n; ++i) {
        if (i) {
            for (int j = i; j; --j) row[j] = row[j - 1] + mint(j) * row[j];
            row[0] = 0;
        }
        for (int j = 0; j < int(keys.size()); ++j) assert(columns[j][i] == row[keys[j]]);
    }
    auto empty = stirling_second_column(n, numeric_limits<int>::max());
    assert(empty == vector<mint>(n + 1));
}

int main() {
    check_bell();
    check_first_column();
    check_second_column();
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
