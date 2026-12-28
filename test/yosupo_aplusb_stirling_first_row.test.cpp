#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/evaluation/taylor_shift.cpp"
#include "../math/combinatorics/stirling_first_row.cpp"

int main() {
    vector<mint> signed_row = {1}, unsigned_row = {1};
    for (int n = 0; n <= 256; ++n) {
        assert(stirling_first_row(n) == signed_row);
        assert(stirling_first_row_unsigned(n) == unsigned_row);
        vector<mint> next_signed(n + 2), next_unsigned(n + 2);
        for (int k = 0; k <= n; ++k) {
            next_signed[k] -= n * signed_row[k];
            next_signed[k + 1] += signed_row[k];
            next_unsigned[k] += n * unsigned_row[k];
            next_unsigned[k + 1] += unsigned_row[k];
        }
        signed_row.swap(next_signed);
        unsigned_row.swap(next_unsigned);
    }
    for (int n : {257, 511, 512, 513, 524, 525, 8191, 8192, 8199, 8205, 65537, 131101}) {
        auto s = stirling_first_row(n);
        auto c = stirling_first_row_unsigned(n);
        assert(int(s.size()) == n + 1 && s.size() == c.size());
        assert(s[0] == 0 && s[n] == 1);
        for (int i = 0; i <= n; ++i) assert(s[i] == ((n - i) & 1 ? -c[i] : c[i]));
        for (mint x : {17, 998244352, 372883719, 55667788}) {
            mint value = 0, product = 1;
            for (int i = n; i >= 0; --i) value = value * x + s[i];
            for (int i = 0; i < n; ++i) product *= x - i;
            assert(value == product);
        }
    }
}
