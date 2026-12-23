#define PROBLEM "https://judge.yosupo.jp/problem/inverse_matrix_mod_2"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../math/gf2/inverse_matrix_mod2.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    vector<DynamicBitset> a(n, DynamicBitset(n));
    string s;
    for (auto &row : a) {
        in.read(s);
        for (int j = 0; j < n; ++j) row.assign(j, s[j] == '1');
    }
    auto inverse = inverse_matrix_mod2(std::move(a));
    if (inverse.empty()) {
        out.puts(-1);
        return 0;
    }
    for (const auto &row : inverse) {
        for (int j = 0; j < n; ++j) s[j] = row.test(j) ? '1' : '0';
        out.puts(s);
    }
}
