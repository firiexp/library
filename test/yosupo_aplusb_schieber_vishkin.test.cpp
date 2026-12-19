#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/path/schieber_vishkin.cpp"

void check(const vector<int>& parent) {
    int n = parent.size();
    const SchieberVishkinLCA tree(parent);
    static mt19937 rng(384);
    vector<int> id(n), permuted(n), depth(n);
    iota(id.begin(), id.end(), 0);
    shuffle(id.begin(), id.end(), rng);
    vector<pair<int, int>> edges;
    if (!n) return;
    permuted[id[0]] = -1;
    for (int i = 1; i < n; ++i) {
        depth[i] = depth[parent[i]] + 1;
        permuted[id[i]] = id[parent[i]];
        edges.emplace_back(id[i], id[parent[i]]);
        if (rng() & 1) swap(edges.back().first, edges.back().second);
    }
    shuffle(edges.begin(), edges.end(), rng);
    const SchieberVishkinLCA relabeled(permuted), undirected(n, edges, id[0]);
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            int x = u, y = v;
            while (depth[x] > depth[y]) x = parent[x];
            while (depth[y] > depth[x]) y = parent[y];
            while (x != y) {
                x = parent[x];
                y = parent[y];
            }
            assert(tree.lca(u, v) == x);
            assert(relabeled.lca(id[u], id[v]) == id[x]);
            assert(undirected.lca(id[u], id[v]) == id[x]);
        }
    }
}

void enumerate(vector<int>& parent) {
    check(parent);
    int n = parent.size();
    if (n == 9) return;
    for (int p = 0; p < n; ++p) {
        parent.push_back(p);
        enumerate(parent);
        parent.pop_back();
    }
}

int main() {
    check({});
    vector<int> parent{-1};
    enumerate(parent);
    mt19937 rng(18473);
    for (int n : {31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257}) {
        for (int rep = 0; rep < 12; ++rep) {
            parent.assign(n, -1);
            for (int v = 1; v < n; ++v) {
                if (rep == 0) parent[v] = 0;
                else if (rep == 1) parent[v] = v - 1;
                else if (rep == 2) parent[v] = (v - 1) / 2;
                else parent[v] = rng() % v;
            }
            check(parent);
        }
    }

    int n = (1 << 19) + 1;
    parent.resize(n);
    iota(parent.begin(), parent.end(), -1);
    const SchieberVishkinLCA path(parent);
    iota(parent.begin(), parent.end(), 1);
    parent.back() = -1;
    const SchieberVishkinLCA reversed(parent), singleton(1, {});
    assert(singleton.lca(0, 0) == 0);
    for (int v = 0; v < n; ++v) {
        assert(path.lca(v, n - 1) == v);
        assert(reversed.lca(v, n - 1 - v) == max(v, n - 1 - v));
        assert(path.lca(v, n - 1 - v) == min(v, n - 1 - v));
    }
}
