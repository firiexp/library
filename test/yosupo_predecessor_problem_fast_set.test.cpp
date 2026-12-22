#define PROBLEM "https://judge.yosupo.jp/problem/predecessor_problem"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/fast_set.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    string bits;
    in.read(n, q, bits);
    FastSet s(n, [&](unsigned i) { return bits[i] == '1'; });
    while (q--) {
        int type, x;
        in.read(type, x);
        if (type == 0) s.insert(x);
        else if (type == 1) s.erase(x);
        else if (type == 2) out.puts(int(s.contains(x)));
        else if (type == 3) out.puts(s.next(x));
        else out.puts(s.prev(x));
    }
}
