#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/centroid/frequency_table_of_tree_distance.cpp"

inline vector<vector<int>> make_tree(const vector<int>& parent) {
    vector<vector<int>> g(parent.size() + 1);
    for (int v = 1; v < (int)g.size(); ++v) {
        g[v].push_back(parent[v - 1]);
        g[parent[v - 1]].push_back(v);
    }
    return g;
}

inline void check(const vector<vector<int>>& g, vector<long long> expected = {}) {
    int n = g.size();
    if (expected.empty()) {
        expected.resize(n);
        for (int s = 0; s < n; ++s) {
            vector<int> distance(n, -1), pending{s};
            distance[s] = 0;
            for (int i = 0; i < n; ++i) {
                int v = pending[i];
                for (int to : g[v]) if (distance[to] == -1) {
                    distance[to] = distance[v] + 1;
                    pending.push_back(to);
                }
            }
            for (int v = s + 1; v < n; ++v) ++expected[distance[v]];
        }
    }
    auto actual = frequency_table_of_tree_distance(g);
    assert(actual == expected);
    vector<pair<int, int>> edges;
    for (int v = 0; v < n; ++v) {
        for (int to : g[v]) if (v < to) edges.emplace_back(to, v);
    }
    auto from_edges = frequency_table_of_tree_distance(n, edges);
    assert(from_edges == expected);
    assert((int)actual.size() == n);
    assert(n == 0 || actual[0] == 0);
    assert(accumulate(actual.begin(), actual.end(), 0LL) == 1LL * n * (n - 1) / 2);
    if (n > 0) assert(all_of(actual.begin(), actual.end(), [](long long x) { return x >= 0; }));
}

int main() {
    check({});
    check(make_tree({}));
    check(make_tree({0}));
    check(make_tree({0, 0, 1, 1, 2, 5, 5}));
    for (int n : {3, 4, 5, 7, 8, 9, 127, 128, 129, 255, 256, 257,
                  511, 512, 513, 1023, 1024, 1025, 4097}) {
        vector<int> parent(n - 1);
        iota(parent.begin(), parent.end(), 0);
        vector<long long> expected(n);
        for (int d = 1; d < n; ++d) expected[d] = n - d;
        check(make_tree(parent), expected);
    }
    int n = 100000;
    vector<long long> star(n);
    star[1] = n - 1;
    star[2] = 1LL * (n - 1) * (n - 2) / 2;
    check(make_tree(vector<int>(n - 1)), star);
    for (int length : {1, 360, 362}) {
        int leaves = 35000;
        int vertices = length + 1 + 2 * leaves;
        vector<int> parent(length);
        iota(parent.begin(), parent.end(), 0);
        parent.insert(parent.end(), leaves, 0);
        parent.insert(parent.end(), leaves, length);
        vector<long long> expected(vertices);
        for (int d = 1; d <= length; ++d) expected[d] = length + 1 - d;
        for (int d = 1; d <= length + 1; ++d) expected[d] += 2LL * leaves;
        expected[2] += 1LL * leaves * (leaves - 1);
        expected[length + 2] += 1LL * leaves * leaves;
        check(make_tree(parent), expected);
    }
    for (int arms : {2, 3, 8}) {
        vector<int> parent{0, 1, 1};
        for (int i = 0; i < arms; ++i) {
            int v = 0;
            for (int j = 0; j < 125 + 2 * i; ++j) {
                parent.push_back(v);
                v = parent.size();
            }
        }
        check(make_tree(parent));
    }
    for (int runs : {1, 2, 3, 4, 5, 9}) {
        vector<int> parent;
        for (int arm = 0; arm < 2; ++arm) {
            int v = 0;
            for (int j = 0; j < 256; ++j) {
                parent.push_back(v);
                v = parent.size();
                if ((j * runs / 256) % 2) parent.push_back(v);
            }
        }
        parent.insert(parent.end(), 15, 0);
        check(make_tree(parent));
    }
    mt19937 rng(244);
    for (int height : {62, 63, 64, 65, 101, 218}) {
        vector<int> p(height);
        iota(p.begin(), p.end(), 0);
        for (int i = 0; i < 400; ++i) p.push_back(rng() % height);
        check(make_tree(p));
        vector<int> perm(p.size() + 1);
        iota(perm.begin(), perm.end(), 0);
        shuffle(perm.begin(), perm.end(), rng);
        vector<vector<int>> g(perm.size());
        for (int i = 1; i < (int)perm.size(); ++i) {
            int a = perm[i], b = perm[p[i - 1]];
            g[a].push_back(b);
            g[b].push_back(a);
        }
        check(g);
    }
    for (int arms : {3, 4, 7, 16, 39}) {
        for (int trial = 0; trial < 7; ++trial) {
            vector<int> p;
            for (int i = 0; i < arms; ++i) {
                int len = trial == 0 ? i + 1 : 1 + rng() % 30;
                p.push_back(0);
                for (int j = 1; j < len; ++j) p.push_back(p.size());
            }
            check(make_tree(p));
        }
    }
    for (int tc = 0; tc < 1200; ++tc) {
        int size = 1 + rng() % 100;
        vector<int> parent(size - 1);
        for (int v = 1; v < size; ++v) parent[v - 1] = rng() % v;
        auto g = make_tree(parent);
        for (auto& neighbors : g) shuffle(neighbors.begin(), neighbors.end(), rng);
        check(g);
    }
}
