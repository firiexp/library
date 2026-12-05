#define PROBLEM "https://judge.yosupo.jp/problem/common_interval_decomposition_tree"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/structure/common_interval_decomposition_tree.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    vector<int> p(n);
    for (int &x : p) sc.read(x);
    CommonIntervalDecompositionTree tree(p);
    pr.println(tree.nodes.size());
    vector<pair<int, int>> order{{tree.root, -1}};
    for (int i = 0; i < (int)order.size(); ++i) {
        auto [v, parent] = order[i];
        const auto &node = tree.nodes[v];
        pr.println(parent, node.l, node.r - 1,
                   node.type == tree.Cut ? "prime" : "linear");
        for (int child : node.children) order.emplace_back(child, i);
    }
}
