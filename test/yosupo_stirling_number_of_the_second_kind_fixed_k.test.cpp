#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind_fixed_k"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/combinatorics/stirling_second_column.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, k;
    sc.read(n, k);
    auto result = stirling_second_column(n, k);
    for (int i = k; i <= n; ++i) {
        pr.print(result[i].val);
        pr.print(i == n ? '\n' : ' ');
    }
}
