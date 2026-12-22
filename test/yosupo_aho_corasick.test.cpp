#define PROBLEM "https://judge.yosupo.jp/problem/aho_corasick"

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/trie/ahocorasick_links.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    AhoCorasickLinks<26, 'a'> aho;
    vector<int> terminal(n);
    string s;
    for (int &id : terminal) {
        sc.read(s);
        id = aho.add(s);
    }
    aho.build();
    pr.puts(aho.size());
    for (int v = 1; v < aho.size(); ++v) {
        pr.print(aho.parent(v));
        pr.print(' ');
        pr.puts(aho.fail(v));
    }
    for (int i = 0; i < n; ++i) {
        pr.print(terminal[i]);
        pr.print(i + 1 == n ? '\n' : ' ');
    }
}
