#define PROBLEM "https://judge.yosupo.jp/problem/segment_add_get_min"

#include <cassert>
#include <cstdint>
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

using ll = long long;
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;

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
    struct Line { ll l, r, a, b; };
    vector<Line> lines;
    lines.reserve(n + q);
    auto read_line = [&]() {
        auto &[l, r, a, b] = lines.emplace_back();
        in.read(l, r, a, b);
    };
    for (int i = 0; i < n; ++i) read_line();
    vector<ll> xs;
    vector<int> upto;
    xs.reserve(q);
    upto.reserve(q + 1);
    for (int i = 0; i < q; ++i) {
        int t;
        in.read(t);
        if (t == 0) read_line();
        else {
            ll x;
            in.read(x);
            xs.push_back(x);
            upto.push_back(lines.size());
        }
    }
    upto.push_back(lines.size());

    LiChaoTree<ll> tree(xs);
    int j = 0;
    for (int i = 0; i < int(upto.size()); ++i) {
        while (j < upto[i]) {
            auto [l, r, a, b] = lines[j++];
            tree.add_segment(a, b, l, r);
        }
        if (i == int(xs.size())) break;
        auto ans = tree.query_with_id(xs[i]);
        if (ans.second == -1) out.puts("INFINITY");
        else out.puts(ans.first);
    }
}
