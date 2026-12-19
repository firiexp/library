#define PROBLEM "https://judge.yosupo.jp/problem/ordered_set"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/radix_ordered_set.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<int> initial(n);
    sc.read(initial);
    RadixOrderedSet st(initial);
    while (q--) {
        unsigned t, x;
        sc.read(t, x);
        if (t == 0) st.insert(x);
        else if (t == 1) st.erase(x);
        else if (t == 2) pr.puts(st.find_by_order(x - 1));
        else if (t == 3) pr.puts(st.order_of_key(x + 1));
        else if (t == 4) pr.puts(st.prev(x));
        else pr.puts(st.next(x));
    }
}
