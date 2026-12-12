#define PROBLEM "https://judge.yosupo.jp/problem/bernoulli_number"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/combinatorics/bernoulli_numbers.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    auto result = bernoulli_numbers(n);
    for (int i = 0; i <= n; ++i) {
        pr.print(result[i].val);
        pr.print(i == n ? '\n' : ' ');
    }
}
