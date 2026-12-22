#define PROBLEM "https://judge.yosupo.jp/problem/point_set_range_composite"
#include <limits>
#include <utility>
#include <vector>
#include <cassert>
#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <queue>
#include <stack>
#include <numeric>
#include <bitset>
#include <cmath>

static const int MOD = 998244353;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
using namespace std;

template<class T> constexpr T INF = ::numeric_limits<T>::max()/32*15+208;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"

#include "../datastructure/segmenttree/segtree.cpp"

struct Monoid{
    using T = array<mint, 2>;
    static T f(T a, T b) { return {a[0]*b[0], a[1]*b[0]+b[1]}; }
    static T e() { return {1, 0}; }
};

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<Monoid::T> values(n);
    sc.read(values);
    SegmentTree<Monoid> seg(values);
    for (int i = 0; i < q; ++i) {
        int a, b, c, d;
        sc.read(a, b, c, d);
        if(!a) seg.set(b, Monoid::T{c, d});
        else {
            auto ans = seg.query(b, c);
            pr.puts((ans[0] * d + ans[1]).val);
        }
    }
    return 0;
}
