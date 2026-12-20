#define PROBLEM "https://judge.yosupo.jp/problem/longest_common_substring"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/suffix/longest_common_substring_pair.cpp"

int main() {
    Scanner sc;
    Printer pr;
    string s, t;
    sc.read(s, t);
    auto match = longest_common_substring<26>(s, t);
    pr.print(match.s_l);
    pr.print(' ');
    pr.print(match.s_r);
    pr.print(' ');
    pr.print(match.t_l);
    pr.print(' ');
    pr.puts(match.t_r);
}
