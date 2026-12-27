#define PROBLEM "https://judge.yosupo.jp/problem/stern_brocot_tree"

#include <algorithm>
#include <cassert>
#include <limits>
#include <utility>
#include <vector>
using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/integer/stern_brocot_tree.cpp"

int main() {
    using namespace SternBrocotTree;

    Scanner sc;
    Printer pr;
    int q;
    sc.read(q);
    while (q--) {
        string op;
        sc.read(op);
        if (op == "ENCODE_PATH") {
            ll a, b;
            sc.read(a, b);
            auto path = encode_path(a, b);
            pr.print((int)path.size());
            for (auto move : path) {
                pr.print(' ');
                pr.print(move.dir == Left ? 'L' : 'R');
                pr.print(' ');
                pr.print(move.steps);
            }
            pr.puts();
        } else if (op == "DECODE_PATH") {
            int k;
            sc.read(k);
            vector<Move> path(k);
            for (int i = 0; i < k; ++i) {
                char c;
                ll steps;
                sc.read(c, steps);
                path[i] = {c == 'L' ? Left : Right, steps};
            }
            auto node = decode_path(path);
            pr.puts(node.num(), node.den());
        } else if (op == "LCA") {
            ll a, b, c, d;
            sc.read(a, b, c, d);
            auto node = lca(a, b, c, d);
            pr.puts(node.num(), node.den());
        } else if (op == "ANCESTOR") {
            ll k, a, b;
            sc.read(k, a, b);
            auto node = ancestor(a, b, k);
            if (node.num() == -1) pr.puts(-1);
            else pr.puts(node.num(), node.den());
        } else {
            ll a, b;
            sc.read(a, b);
            auto node = range(a, b);
            pr.puts(node.p, node.q, node.r, node.s);
        }
    }
    return 0;
}
