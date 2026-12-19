#define PROBLEM "https://judge.yosupo.jp/problem/prefix_substring_lcs"

#include <bits/stdc++.h>
using namespace std;

#include "../string/subsequence/prefix_substring_lcs.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int q;
    string s, t;
    sc.read(q, s, t);
    PrefixSubstringLCS lcs(s, t);
    while (q--) {
        unsigned a, b, c;
        sc.read(a, b, c);
        pr.puts(unsigned(lcs.query(a, b, c)));
    }
}
