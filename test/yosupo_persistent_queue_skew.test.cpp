#define PROBLEM "https://judge.yosupo.jp/problem/persistent_queue"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/container/skew_persistent_queue.cpp"

int main() {
    Scanner in;
    Printer out;
    int q;
    in.read(q);
    SkewPersistentQueue<int> queue(q);
    for (int i = 0; i < q; ++i) {
        int type, version;
        in.read(type, version);
        ++version;
        if (type == 0) {
            int x;
            in.read(x);
            queue.push(version, x);
        } else {
            out.puts(queue.front(version));
            queue.pop(version);
        }
    }
}
