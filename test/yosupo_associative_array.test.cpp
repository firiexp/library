#define PROBLEM "https://judge.yosupo.jp/problem/associative_array"

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/container/hash_map.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int q;
    in.read(q);
    HashMap<long long, long long> values;
    while (q--) {
        int type;
        long long k;
        in.read(type, k);
        if (type == 0) {
            long long v;
            in.read(v);
            values[k] = v;
        } else {
            auto p = values.find(k);
            out.println(p ? *p : 0LL);
        }
    }
}
