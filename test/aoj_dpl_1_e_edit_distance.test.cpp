#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/DPL_1_E"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../string/subsequence/edit_distance.cpp"

int main() {
    Scanner in;
    Printer out;
    string a, b;
    in.read(a, b);
    out.puts(edit_distance(a, b));
}
