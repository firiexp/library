#define PROBLEM "https://judge.yosupo.jp/problem/static_range_count_distinct"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/range_statistics/offline_range_distinct.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<long long> a(n);
    in.read(a);
    auto read = [&]() {
        unsigned l, r;
        in.read(l, r);
        return pair<int, int>(l, r);
    };
    offline_range_distinct(a, q, read, [&](unsigned x) { out.puts(x); });
}
