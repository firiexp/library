#define PROBLEM "https://judge.yosupo.jp/problem/static_range_inversions_query"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/segmenttree/binaryindexedtree.cpp"
#include "../util/offline/mo.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<int> a(n);
    for (int i = 0; i < n; ++i) sc.read(a[i]);
    vector<int> xs = a;
    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    for (int i = 0; i < n; ++i) {
        a[i] = lower_bound(xs.begin(), xs.end(), a[i]) - xs.begin();
    }

    vector<Query> qs(q);
    for (int i = 0; i < q; ++i) {
        int l, r;
        sc.read(l, r);
        qs[i] = Query(l, r, i);
    }
    BIT<int> bit((int)xs.size());
    vector<long long> ans(q);
    long long inv = 0;
    int len = 0;

    auto add_left = [&](int idx) {
        int x = a[idx];
        inv += bit.sum(x);
        bit.add(x, 1);
        ++len;
    };
    auto add_right = [&](int idx) {
        int x = a[idx];
        inv += len - bit.sum(x + 1);
        bit.add(x, 1);
        ++len;
    };
    auto erase_left = [&](int idx) {
        int x = a[idx];
        inv -= bit.sum(x);
        bit.add(x, -1);
        --len;
    };
    auto erase_right = [&](int idx) {
        int x = a[idx];
        inv -= len - bit.sum(x + 1);
        bit.add(x, -1);
        --len;
    };

    mo_solve(n, qs, add_left, add_right, erase_left, erase_right,
             [&](int no) { ans[no] = inv; });
    for (auto x : ans) pr.println(x);
    return 0;
}
