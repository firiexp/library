#define PROBLEM "https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound"

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_sum_leq.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n);
    in.read(q);
    vector<long long> a(n);
    for (int i = 0; i < n; ++i) in.read(a[i]);
    auto read = [&]() {
        int l, r;
        long long x;
        in.read(l);
        in.read(r);
        in.read(x);
        return tuple(l, r, x);
    };
    static_range_sum_leq(a, q, read, [&](int count, long long sum) { out.puts(count, sum); });
}
