#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_9_C"

#include <algorithm>
#include <string>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/heap/binaryheap.cpp"

int main() {
    Scanner sc;
    Printer pr;

    binary_heap<int> pq;
    string op;
    while (true) {
        sc.read(op);
        if (op == "end") break;
        if (op == "insert") {
            int x;
            sc.read(x);
            pq.emplace(x);
        } else {
            pr.println(pq.top());
            pq.pop();
        }
    }
    return 0;
}
