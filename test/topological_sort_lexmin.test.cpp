#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/directed/topological_sort.cpp"

vector<int> brute(const vector<vector<int>> &g) {
    int n = g.size();
    vector<int> order(n), position(n);
    iota(order.begin(), order.end(), 0);
    do {
        for (int i = 0; i < n; ++i) position[order[i]] = i;
        bool valid = true;
        for (int v = 0; v < n && valid; ++v) {
            for (int to : g[v]) {
                if (position[v] >= position[to]) {
                    valid = false;
                    break;
                }
            }
        }
        if (valid) return order;
    } while (next_permutation(order.begin(), order.end()));
    return {};
}

vector<int> recursive_order(const vector<vector<int>> &g) {
    vector<int> state(g.size()), order;
    auto visit = [&](auto &&self, int v) -> bool {
        if (state[v]) return state[v] == 2;
        state[v] = 1;
        for (int to : g[v])
            if (!self(self, to)) return false;
        state[v] = 2;
        order.push_back(v);
        return true;
    };
    for (int v = 0; v < (int)g.size(); ++v)
        if (!visit(visit, v)) return {};
    reverse(order.begin(), order.end());
    return order;
}

void check(const vector<vector<int>> &g) {
    assert(topological_sort(g) == recursive_order(g));
    assert(topological_sort_lexmin(g) == brute(g));
}

void path_check() {
    for (int n : {1, 2, 31, 32, 33, 34, 4096}) {
        vector<vector<int>> g(n);
        for (int i = 1; i < n; ++i) g[i - 1] = {i, i};
        vector<int> expected(n);
        iota(expected.begin(), expected.end(), 0);
        assert(topological_sort(g) == expected);
        g.back().push_back(n / 2);
        assert(topological_sort(g).empty());
    }
}

vector<int> ordered_by_set(const vector<vector<int>> &g) {
    int n = g.size();
    vector<int> degree(n), order;
    for (const auto &edges : g)
        for (int to : edges) ++degree[to];
    set<int> ready;
    for (int v = 0; v < n; ++v)
        if (degree[v] == 0) ready.insert(v);
    while (!ready.empty()) {
        int v = *ready.begin();
        ready.erase(ready.begin());
        order.push_back(v);
        for (int to : g[v])
            if (--degree[to] == 0) ready.insert(to);
    }
    if ((int)order.size() != n) return {};
    return order;
}

void check_frontier() {
    mt19937 rng(712);
    for (int n : {2, 3, 31, 32, 33, 63, 64, 65, 127, 128, 129, 4097, 20000}) {
        vector<int> ids(n);
        iota(ids.begin(), ids.end(), 0);
        vector<vector<int>> g(n);
        for (int i = 1; i < n; ++i) g[n - 1].push_back(n - 1 - i);
        assert(topological_sort_lexmin(g) == ordered_by_set(g));
        g.assign(n, {});
        for (int i = 1; i < n; ++i) g[i].push_back(0);
        assert(topological_sort_lexmin(g) == ordered_by_set(g));
        for (int width : {1, 2, 3, 8, 63, 64, 65, 1999}) {
            if (width >= n) break;
            shuffle(ids.begin(), ids.end(), rng);
            g.assign(n, {});
            for (int i = width; i < n; ++i) {
                g[ids[i - width]].push_back(ids[i]);
                if (rng() % 3 == 0) g[ids[i - width]].push_back(ids[i]);
                if (rng() % 2) g[ids[rng() % i]].push_back(ids[i]);
            }
            assert(topological_sort_lexmin(g) == ordered_by_set(g));
            g[ids[width]].push_back(ids[0]);
            assert(topological_sort_lexmin(g).empty());
        }
    }
}

int main() {
    check_frontier();
    path_check();
    for (int n = 0; n <= 4; ++n) {
        for (unsigned mask = 0; mask < (1u << (n * n)); ++mask) {
            vector<vector<int>> g(n);
            for (int v = 0; v < n; ++v) {
                for (int to = 0; to < n; ++to) {
                    if (mask >> (v * n + to) & 1) g[v].push_back(to);
                }
            }
            check(g);
        }
    }
    vector<vector<int>> g{{}, {0, 0}, {0}, {}};
    check(g);
    assert((topological_sort_lexmin(g) == vector<int>{1, 2, 0, 3}));
    mt19937 rng(345);
    for (int t = 0; t < 500; ++t) {
        int n = 1 + rng() % 8;
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        g.assign(n, {});
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                if ((t % 2 == 0 || i < j) && rng() % 4 == 0) {
                    g[order[i]].push_back(order[j]);
                    if (rng() % 3 == 0) g[order[i]].push_back(order[j]);
                }
            }
        }
        check(g);
    }
    int n = 200000;
    g.assign(n, {});
    vector<int> expected(n);
    iota(expected.begin(), expected.end(), 0);
    assert(topological_sort_lexmin(g) == expected);
    assert(topological_sort(g) == vector<int>(expected.rbegin(), expected.rend()));
    for (int i = 0; i + 1 < n; ++i) g[i].push_back(i + 1);
    assert(topological_sort_lexmin(g) == expected);
    assert(topological_sort(g) == expected);
    g.back().push_back(0);
    assert(topological_sort(g).empty());
    assert(topological_sort_lexmin(g).empty());
}
