#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/unionfind/quickfind.cpp"

int main() {
    QuickFind empty(0);
    static_assert(is_same_v<decltype(empty.size(0)), int>);
    assert(empty.count() == 0);
    mt19937 rng(331);
    for (int n = 1; n <= 60; ++n) {
        for (int tc = 0; tc < 20; ++tc) {
            QuickFind uf(n);
            vector<int> component(n);
            iota(component.begin(), component.end(), 0);
            vector<int> label = component, sum = component;
            auto verify = [&]() {
                assert(uf.count() == int(set<int>(component.begin(), component.end()).size()));
                for (int v = 0; v < n; ++v) {
                    vector<int> expected;
                    for (int u = 0; u < n; ++u) {
                        if (component[u] == component[v]) expected.push_back(u);
                    }
                    assert(uf.size(v) == int(expected.size()));
                    assert(uf.size(v) == int(uf.components(v).size()));
                    auto actual = uf.components(v);
                    sort(actual.begin(), actual.end());
                    assert(actual == expected);
                    assert(label[v] == uf.root(v));
                    assert(sum[label[v]] == accumulate(expected.begin(), expected.end(), 0));
                }
            };
            verify();
            for (int step = 0; step < 100; ++step) {
                int u = rng() % n, v = rng() % n;
                if (n >= 4 && step == 0) u = 1, v = 2;
                if (n >= 4 && step == 1) u = 0, v = 2;
                if (n >= 4 && step == 2) u = 1, v = 3;
                int from = component[v], to = component[u];
                int keep = uf.root(u), absorbed = uf.root(v);
                if (uf.size(keep) < uf.size(absorbed)) swap(keep, absorbed);
                int calls = 0;
                auto merged = uf.unite(u, v, [&](int a, int b) {
                    ++calls;
                    assert(a == keep && b == absorbed);
                    assert(uf.root(a) == a && uf.root(b) == b);
                    for (int x : uf.components(b)) {
                        assert(label[x] == b && uf.root(x) == b);
                        label[x] = a;
                    }
                    sum[a] += sum[b];
                });
                assert(bool(merged) == (from != to) && calls == int(bool(merged)));
                assert(merged.keep == keep && merged.absorbed == (from == to ? -1 : absorbed));
                for (int &c : component) if (c == from) c = to;
                verify();
                auto repeated = uf.unite(v, u);
                assert(!repeated);
                verify();
            }
        }
    }
}
