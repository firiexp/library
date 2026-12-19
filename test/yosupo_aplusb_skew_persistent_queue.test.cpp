#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/container/skew_persistent_queue.cpp"

void check(const SkewPersistentQueue<int> &q, int v, const deque<int> &a) {
    assert(q.empty(v) == a.empty());
    assert(q.size(v) == int(a.size()));
    if (a.empty()) return;
    assert(q.front(v) == a.front() && q.back(v) == a.back());
    for (int i = 0; i < int(a.size()); ++i) assert(q.get(v, i) == a[i]);
}

int main() {
    mt19937 rng(5106);
    for (int trial = 0; trial < 32; ++trial) {
        SkewPersistentQueue<int> q(trial % 2 ? 0 : 3000);
        vector<deque<int>> states(1);
        check(q, 0, states[0]);
        for (int i = 1; i <= 3000; ++i) {
            int v = rng() % 4 ? i - 1 : rng() % i;
            auto a = states[v];
            int next;
            if (a.empty() || rng() % 3) {
                int x = int(rng() % 1000) - 500;
                next = q.push(v, x);
                a.push_back(x);
            } else {
                next = q.pop(v);
                a.pop_front();
            }
            states.push_back(move(a));
            assert(next == i);
            check(q, v, states[v]);
            check(q, i, states[i]);
            int old = rng() % (i + 1);
            check(q, old, states[old]);
        }
    }

    SkewPersistentQueue<int> q;
    int v = 0;
    vector<int> path{v};
    for (int i = 0; i < 65537; ++i) {
        v = q.push(v, i);
        path.push_back(v);
        for (int j = 1; j <= i + 1; j *= 2) assert(q.get(v, i + 1 - j) == i + 1 - j);
    }
    for (int i = 1; i < int(path.size()); ++i) {
        int s = q.push(path[i], -i);
        assert(q.front(s) == 0 && q.back(s) == -i);
    }
    for (int i = 0; i <= 65536; ++i) {
        int a = q.pop(v);
        int b = q.pop(v);
        assert(q.front(v) == i && q.size(v) == 65537 - i);
        if (i != 65536) assert(q.front(a) == i + 1 && q.front(b) == i + 1);
        else assert(q.empty(a) && q.empty(b));
        v = a;
    }
    check(q, v, {});
    int fresh = q.push(v, 87);
    check(q, fresh, {87});
    check(q, path[3], {0, 1, 2});

    struct Value {
        int x;
        explicit Value(int x) : x(x) {}
    };
    SkewPersistentQueue<Value> objects;
    int a = objects.push(0, Value(11));
    int b = objects.push(a, Value(23));
    int c = objects.pop(b);
    assert(objects.front(a).x == 11 && objects.front(c).x == 23);
}
