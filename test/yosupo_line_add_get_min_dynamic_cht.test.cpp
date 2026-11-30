#define PROBLEM "https://judge.yosupo.jp/problem/line_add_get_min"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/cht/dynamic_cht.cpp"

int main() {
    Scanner in;
    Printer out;
    DynamicCHT<long long> cht;
    int n, q;
    in.read(n, q);
    auto add = [&] {
        long long a, b;
        in.read(a, b);
        cht.add_line(a, b);
    };
    for (int i = 0; i < n; ++i) add();
    while (q--) {
        int type;
        in.read(type);
        if (type == 0) add();
        else {
            long long x;
            in.read(x);
            out.println(cht.query(x));
        }
    }
}
