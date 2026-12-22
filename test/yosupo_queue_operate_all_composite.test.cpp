#define PROBLEM "https://judge.yosupo.jp/problem/queue_operate_all_composite"

#include <cassert>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

static const int MOD = 998244353;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../datastructure/static_range/swag.cpp"

struct Monoid {
    using T = pair<mint, mint>;
    static T f(T a, T b) {
        return {a.first * b.first, a.second * b.first + b.second};
    }
    static T e() { return {1, 0}; }
};

int main() {
    static Scanner sc;
    static Printer pr;
    int q;
    sc.read(q);
    SWAG<Monoid> que;
    while (q--) {
        int t;
        sc.read(t);
        if (t == 0) {
            int a, b;
            sc.read(a, b);
            que.push({a, b});
        } else if (t == 1) {
            que.pop();
        } else {
            int x;
            sc.read(x);
            auto [a, b] = que.fold();
            pr.puts((a * x + b).val);
        }
    }
}
