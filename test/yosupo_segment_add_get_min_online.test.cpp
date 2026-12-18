#define PROBLEM "https://judge.yosupo.jp/problem/segment_add_get_min"

#include <cassert>
#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../datastructure/cht/li_chao_tree.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    OnlineLiChaoTree<ll> tree(-1000000000LL, 1000000001LL);
    for (int i = 0; i < n; ++i) {
        ll l, r, a, b;
        in.read(l, r, a, b);
        tree.add_segment(a, b, l, r);
    }
    while (q--) {
        int type;
        in.read(type);
        if (type == 0) {
            ll l, r, a, b;
            in.read(l, r, a, b);
            tree.add_segment(a, b, l, r);
        } else {
            ll x;
            in.read(x);
            auto result = tree.query_with_id(x);
            if (result.second == -1) out.puts("INFINITY");
            else out.puts(result.first);
        }
    }
}
