#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/centroid/nearest_active_vertex.cpp"

void check(const vector<vector<int>> &g, mt19937 &rng) {
    int n = g.size();
    NearestActiveVertex nearest(g);
    vector<vector<int>> distance(n, vector<int>(n, -1));
    for(int start = 0; start < n; ++start) {
        queue<int> q;
        q.push(start);
        distance[start][start] = 0;
        while(!q.empty()) {
            int v = q.front();
            q.pop();
            for(int u : g[v]) if(distance[start][u] == -1) {
                distance[start][u] = distance[start][v] + 1;
                q.push(u);
            }
        }
        assert(nearest.nearest(start) == make_pair(-1, -1));
    }
    vector<bool> active(n);
    auto validate = [&]() {
        const auto &view = nearest;
        for(int v = 0; v < n; ++v) {
            optional<pair<int, int>> expected;
            for(int u = 0; u < n; ++u) if(active[u]) {
                pair<int, int> candidate{distance[v][u], u};
                if(!expected || candidate < *expected) expected = candidate;
            }
            assert(view.nearest(v) == expected.value_or(make_pair(-1, -1)));
        }
    };
    if(n == 0) return;
    for(int step = 0; step < 500; ++step) {
        int v = rng() % n;
        bool enabled = rng() % 2;
        nearest.set_active(v, enabled);
        nearest.set_active(v, enabled);
        active[v] = enabled;
        validate();
    }
    for(int v = 0; v < n; ++v) nearest.set_active(v, false);
    fill(active.begin(), active.end(), false);
    validate();
    for(int v = 0; v < n; ++v) {
        nearest.set_active(v, true);
        active[v] = true;
        validate();
    }
    for(int v = 0; v < n; ++v) {
        nearest.set_active(v, false);
        active[v] = false;
        validate();
    }
}

void check_branches(int n, int shape, mt19937 &rng) {
    vector<int> ids(n);
    iota(ids.begin(), ids.end(), 0);
    shuffle(ids.begin(), ids.end(), rng);
    vector<vector<int>> g(n);
    for (int i = 1; i < n; ++i) {
        int p = shape == 0 ? i - 1 : shape == 1 ? 0 : shape == 2 ? (i - 1) / 2 :
                shape == 3 ? (i <= n / 2 ? i - 1 : i - n / 2 - 1) : int(rng() % i);
        int u = ids[i], v = ids[p];
        g[u].push_back(v);
        g[v].push_back(u);
    }
    NearestActiveVertex tree(g);
    vector<char> active(n);
    auto validate = [&] {
        vector<pair<int, int>> best(n, {-1, -1});
        queue<int> q;
        for (int v = 0; v < n; ++v) {
            if (!active[v]) continue;
            best[v] = {0, v};
            q.push(v);
        }
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int u : g[v]) {
                if (best[u].first != -1) continue;
                best[u] = {best[v].first + 1, best[v].second};
                q.push(u);
            }
        }
        for (int v = 0; v < n; ++v) assert(tree.nearest(v) == best[v]);
    };
    for (int i = 0; i < 32; ++i) {
        int v = rng() % n;
        active[v] ^= 1;
        tree.set_active(v, active[v]);
        validate();
    }
    for (bool enabled : {true, false}) {
        shuffle(ids.begin(), ids.end(), rng);
        for (int i = 0; i < n; ++i) {
            tree.set_active(ids[i], enabled);
            active[ids[i]] = enabled;
            if (i % max(1, n / 8) == 0) validate();
        }
        validate();
    }
}

void check_leaves(int k) {
    int a = 2 * k + 1, b = a + 1;
    vector<vector<int>> g(b + 1);
    auto connect = [&](int u, int v) {
        g[u].push_back(v);
        g[v].push_back(u);
    };
    connect(a, b);
    for (int i = 2 * k; i >= 0; --i) connect(i, i % 2 ? a : b);
    NearestActiveVertex tree(g);
    tree.set_active(2 * k, true);
    assert(tree.nearest(a) == make_pair(2, 2 * k));
    assert(tree.nearest(1) == make_pair(3, 2 * k));
    tree.set_active(2 * k - 1, true);
    tree.set_active(b, true);
    assert(tree.nearest(0) == make_pair(1, b));
    assert(tree.nearest(a) == make_pair(1, 2 * k - 1));
    tree.set_active(a, true);
    tree.set_active(1, true);
    tree.set_active(2 * k - 1, false);
    assert(tree.nearest(3) == make_pair(1, a));
    tree.set_active(a, false);
    assert(tree.nearest(3) == make_pair(2, 1));
    tree.set_active(1, false);
    assert(tree.nearest(3) == make_pair(2, b));
    tree.set_active(b, false);
    assert(tree.nearest(3) == make_pair(3, 2 * k));
    tree.set_active(2 * k, false);
    assert(tree.nearest(0) == make_pair(-1, -1));
    tree.set_active(0, true);
    assert(tree.nearest(a) == make_pair(2, 0));
    assert(tree.nearest(3) == make_pair(3, 0));
}

int main() {
    for (int k : {63, 64, 65, 4095, 4096, 4097}) check_leaves(k);
    mt19937 rng(338);
    for (int n : {63, 64, 65, 257, 1024, 4097}) {
        for (int shape = 0; shape < 5; ++shape) check_branches(n, shape, rng);
    }
    check({}, rng);
    check({{}}, rng);
    for(int tc = 0; tc < 240; ++tc) {
        int n = 2 + rng() % 35;
        vector<vector<int>> g(n);
        for(int v = 1; v < n; ++v) {
            int p = tc % 3 == 0 ? v - 1 : tc % 3 == 1 ? 0 : rng() % v;
            g[p].push_back(v);
            g[v].push_back(p);
        }
        check(g, rng);
    }
}
