#define PROBLEM "https://judge.yosupo.jp/problem/eertree"

#include <bits/stdc++.h>

using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/palindrome/palindromic_tree.cpp"

int main() {
    Scanner sc;
    Printer pr;

    string s;
    sc.read(s);
    PalindromicTree<26, 'a', true> pt(s);
    int n = pt.nodes.size();
    pr.puts(n - 2);
    for (int v = 2; v < n; ++v) {
        pr.puts(pt.nodes[v].parent - 1, pt.nodes[v].link - 1);
    }
    for (int i = 0; i < (int)pt.path.size(); ++i) {
        if (i) pr.print(' ');
        pr.print(pt.path[i] - 1);
    }
    pr.puts();
    return 0;
}
