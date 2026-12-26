#define PROBLEM "https://judge.yosupo.jp/problem/unionfind_with_potential"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/unionfind/weightedunionfind.cpp"

struct PotentialGroup {
    struct T {
        int v;

        T(long long x = 0) {
            x %= 998244353;
            if (x < 0) x += 998244353;
            v = (int)x;
        }

        friend bool operator==(const T &lhs, const T &rhs) {
            return lhs.v == rhs.v;
        }
    };

    static T op(T lhs, const T &rhs) {
        lhs.v += rhs.v;
        if (lhs.v >= 998244353) lhs.v -= 998244353;
        return lhs;
    }

    static T inv(T x) {
        if (x.v) x.v = 998244353 - x.v;
        return x;
    }

    static T e() {
        return T(0);
    }
};

int main() {
    Scanner sc;
    Printer pr;

    int n, q;
    sc.read(n, q);
    WeightedUnionFind<PotentialGroup> uf(n);
    while (q--) {
        int t, u, v;
        sc.read(t, u, v);
        if (t == 0) {
            int x;
            sc.read(x);
            PotentialGroup::T w(x);
            pr.puts(uf.unite(v, u, w).ok);
        } else {
            auto d = uf.try_diff(v, u);
            pr.puts(d ? d->v : -1);
        }
    }
    return 0;
}
