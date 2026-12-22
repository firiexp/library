#define PROBLEM "https://judge.yosupo.jp/problem/cartesian_tree"

#include <bits/stdc++.h>

using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/structure/cartesian_tree.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    vector<int> a(n);
    for (auto &&x : a) sc.read(x);

    auto tree = cartesian_tree<false>(a);
    tree.parent[tree.root] = tree.root;
    pr.puts(tree.parent);
    return 0;
}
