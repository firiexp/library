#define PROBLEM "https://judge.yosupo.jp/problem/segment_add_get_min"

#include <cassert>
#include <cstdint>
#include <algorithm>
#include <deque>
#include <limits>
#include <vector>

using ll = long long;
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/cht/li_chao_tree.cpp"

int main() {
    Scanner in;
    Printer out;

    int n, q;
    in.read(n, q);
    struct Segment {
        ll l, r, a, b;
    };
    vector<Segment> init(n);
    for (int i = 0; i < n; ++i) {
        in.read(init[i].l, init[i].r, init[i].a, init[i].b);
    }

    struct Query {
        int t;
        ll l, r, a, b, p;
    };
    vector<Query> qs;
    qs.reserve(q);
    vector<ll> xs;
    xs.reserve(q);

    for (int i = 0; i < q; ++i) {
        int t;
        in.read(t);
        if (!t) {
            ll l, r, a, b;
            in.read(l, r, a, b);
            qs.push_back({0, l, r, a, b, 0});
        } else {
            ll p;
            in.read(p);
            qs.push_back({1, 0, 0, 0, 0, p});
            xs.push_back(p);
        }
    }

    LiChaoTree<ll> li(xs);
    for (auto s : init) li.add_segment(s.a, s.b, s.l, s.r);

    for (auto qu : qs) {
        if (qu.t == 0) {
            li.add_segment(qu.a, qu.b, qu.l, qu.r);
        } else {
            auto ans = li.query_with_id(qu.p);
            if (ans.second == -1) out.puts("INFINITY");
            else out.puts(ans.first);
        }
    }
    return 0;
}
