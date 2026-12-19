#define PROBLEM "https://judge.yosupo.jp/problem/set_xor_min"

#include <bits/stdc++.h>

using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/xor_min_set.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int q;
    sc.read(q);
    XorMinSet trie;
    trie.reserve(q);
    while (q--) {
        int t;
        unsigned int x;
        sc.read(t, x);
        if (t == 0) {
            trie.insert(x);
        } else if (t == 1) {
            trie.erase(x);
        } else {
            pr.puts(trie.xor_min(x));
        }
    }
    return 0;
}
