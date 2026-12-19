#define PROBLEM "https://judge.yosupo.jp/problem/static_range_frequency"

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_frequency.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<int> a(n);
    for (int& x : a) in.read(x);

    StaticRangeFrequency<int> positions(a);
    while (q--) {
        int l, r, x;
        in.read(l, r, x);
        out.puts(positions.freq(l, r, x));
    }
}
