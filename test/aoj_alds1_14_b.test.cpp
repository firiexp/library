#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_14_B"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/pattern_matching/kmp.cpp"

int main() {
    static Scanner sc;
    static Printer pr;
    string text, pattern;
    sc.read(text, pattern);
    for (int i : kmp_search(text, pattern)) pr.puts(i);
}
