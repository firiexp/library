#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ITP1_11_C"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../util/misc/dice.cpp"

int main() {
    Scanner sc;
    Printer pr;
    Dice<> a, b;
    sc.read(a.u, a.f, a.r, a.l, a.b, a.d);
    sc.read(b.u, b.f, b.r, b.l, b.b, b.d);
    for (const auto& pose : a.orientations()) {
        if (pose == b) {
            pr.println("Yes");
            return 0;
        }
    }
    pr.println("No");
}
