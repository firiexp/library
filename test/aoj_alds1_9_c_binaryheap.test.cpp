#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_9_C"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/heap/binaryheap.cpp"

int main() {
    Scanner sc;
    Printer pr;

    BinaryHeap<int> pq;
    string op;
    while (true) {
        sc.read(op);
        if (op == "end") break;
        if (op == "insert") {
            int x;
            sc.read(x);
            pq.push(x);
        } else {
            pr.println(pq.top());
            pq.pop();
        }
    }
    return 0;
}
