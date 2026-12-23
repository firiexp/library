#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_10_C"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/subsequence/lcs_restore.cpp"

int main() {
    Scanner in;
    Printer out;
    int q;
    in.read(q);
    while (q--) {
        string a, b;
        in.read(a, b);
        out.puts((int)lcs_restore(a, b).size());
    }
}
