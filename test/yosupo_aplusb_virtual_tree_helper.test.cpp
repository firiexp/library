#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/subtree/auxtree.cpp"
#include "../tree/subtree/auxtree.cpp"

struct F {};

void check_subsets(const AuxTree& vt, const vector<vector<int>>& graph, int root) {
    int n = graph.size();
    vector<int> parent(n, -1), depth(n), order;
    auto visit = [&](auto&& self, int v, int p) -> void {
        order.push_back(v);
        for (int u : graph[v]) if (u != p) {
            parent[u] = v;
            depth[u] = depth[v] + 1;
            self(self, u, v);
        }
    };
    visit(visit, root, -1);
    vector<vector<int>> lca(n, vector<int>(n));
    for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v) {
        int a = u, b = v;
        while (depth[a] > depth[b]) a = parent[a];
        while (depth[b] > depth[a]) b = parent[b];
        while (a != b) {
            a = parent[a];
            b = parent[b];
        }
        lca[u][v] = a;
        assert(vt.lca(u, v) == a);
        assert(vt.distance(u, v) == depth[u] + depth[v] - 2 * depth[a]);
    }
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
        vector<int> input;
        for (int v = n - 1; v >= 0; --v) if ((mask >> v) & 1) input.push_back(v);
        if (!input.empty()) input.push_back(input.front());
        vector<bool> retained(n);
        for (int u : input) for (int v : input) retained[lca[u][v]] = true;
        vector<int> vertices, parents;
        for (int v : order) if (retained[v]) {
            vertices.push_back(v);
            int p = parent[v];
            while (p != -1 && !retained[p]) p = parent[p];
            parents.push_back(p);
        }
        auto result = vt.make(input);
        assert(result.vertices == vertices && result.parent == parents);
        assert(result.root == (vertices.empty() ? -1 : vertices.front()));
    }
}

void check_binary_tree() {
    int n = 8191;
    AuxTree vt(n);
    for (int v = 1; v < n; ++v) vt.add_edge((v - 1) / 2, v);
    vt.build();
    vector<int> order, rank(n);
    auto dfs = [&](auto &&self, int v) -> void {
        if (v >= n) return;
        rank[v] = order.size();
        order.push_back(v);
        self(self, 2 * v + 1);
        self(self, 2 * v + 2);
    };
    dfs(dfs, 0);

    mt19937 rng(812);
    for (int k : {1, 2, 3, 31, 32, 33, 64, 65, 511, 512, 4000, 20000}) {
        vector<int> input(k), selected(n), below(n);
        for (int &v : input) {
            v = rng() % n;
            selected[v] = 1;
        }
        for (int v = n - 1; v >= 0; --v) {
            if (below[v] == 2) selected[v] = 1;
            if (v && (selected[v] || below[v])) ++below[(v - 1) / 2];
        }
        vector<int> vertices, parents;
        for (int v : order) if (selected[v]) {
            int p = v;
            while (p && !selected[(p - 1) / 2]) p = (p - 1) / 2;
            vertices.push_back(v);
            parents.push_back(p ? (p - 1) / 2 : -1);
        }
        auto check = [&]() {
            auto tree = vt.make(input);
            assert(tree.root == vertices[0]);
            assert(tree.vertices == vertices);
            assert(tree.parent == parents);
        };
        check();
        sort(input.begin(), input.end(), [&](int a, int b) { return rank[a] < rank[b]; });
        check();
        reverse(input.begin(), input.end());
        check();
    }
}

void check_all_small_trees() {
    for (int n = 1; n <= 5; ++n) {
        int count = 1;
        for (int i = 0; i < n - 2; ++i) count *= n;
        for (int code = 0; code < count; ++code) {
            vector<vector<int>> graph(n);
            vector<int> sequence(max(0, n - 2)), degree(n, 1);
            int digits = code;
            for (int& v : sequence) {
                v = digits % n;
                digits /= n;
                ++degree[v];
            }
            for (int v : sequence) {
                int u = find(degree.begin(), degree.end(), 1) - degree.begin();
                graph[u].push_back(v);
                graph[v].push_back(u);
                --degree[u];
                --degree[v];
            }
            if (n > 1) {
                int u = find(degree.begin(), degree.end(), 1) - degree.begin();
                int v = find(degree.begin() + u + 1, degree.end(), 1) - degree.begin();
                graph[u].push_back(v);
                graph[v].push_back(u);
            }
            AuxTree vt(graph, n - 1);
            for (int root = n - 1; root >= 0; --root) {
                if (root != n - 1) vt.build(root);
                check_subsets(vt, graph, root);
            }
        }
    }
}

void self_check() {
    AuxTree fixed(7);
    for (int v = 1; v < 7; ++v) fixed.add_edge((v - 1) / 2, v);
    fixed.build();
    auto check_fixed = [&](const vector<int> &input, int root, const vector<int> &vertices, const vector<int> &parent) {
        auto tr = fixed.make(input);
        assert(tr.root == root && tr.vertices == vertices && tr.parent == parent);
    };
    for (int repeat = 0; repeat < 3; ++repeat) {
        check_fixed({6, 3, 5, 4, 3}, 0, {0, 1, 3, 4, 2, 5, 6}, {-1, 0, 1, 1, 0, 2, 2});
        check_fixed({}, -1, {}, {});
        check_fixed(vector<int>(10000, 4), 4, {4}, {-1});
        check_fixed({4, 3}, 1, {1, 3, 4}, {-1, 1, 1});
        check_fixed({0, 4, 6}, 0, {0, 4, 6}, {-1, 0, 0});
    }
    mt19937 rng(5);
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % 30, root = rng() % n;
        AuxTree vt(n);
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            int p = tc % 3 == 0 ? 0 : tc % 3 == 1 ? v - 1 : rng() % v;
            vt.add_edge(p, v);
            g[p].push_back(v);
            g[v].push_back(p);
        }
        vt.build(root);
        vector<int> parent(n, -1), depth(n), order{root};
        for (int i = 0; i < n; ++i) for (int u : g[order[i]]) if (u != parent[order[i]]) {
            parent[u] = order[i];
            depth[u] = depth[order[i]] + 1;
            order.push_back(u);
        }
        auto lca = [&](int u, int v) {
            while (u != v) {
                if (depth[u] < depth[v]) swap(u, v);
                u = parent[u];
            }
            return u;
        };
        for (int query = 0; query < 30; ++query) {
            vector<int> input(query % 10);
            for (int &v : input) v = rng() % n;
            if (query % 3 == 0) fill(input.begin(), input.end(), root);
            set<int> expected(input.begin(), input.end());
            for (int u : input) for (int v : input) expected.insert(lca(u, v));
            auto tr = vt.make(input);
            assert(tr.vertices.size() == expected.size());
            assert(tr.parent.size() == expected.size());
            assert(set<int>(tr.vertices.begin(), tr.vertices.end()) == expected);
            if (expected.empty()) {
                assert(tr.root == -1);
                continue;
            }
            assert(tr.root == tr.vertices.front());
            set<int> visited;
            for (int i = 0; i < (int)tr.vertices.size(); ++i) {
                int v = tr.vertices[i], p = parent[v];
                while (p != -1 && !expected.count(p)) p = parent[p];
                assert(tr.parent[i] == p);
                assert(p == -1 ? v == tr.root : visited.count(p));
                visited.insert(v);
            }
            auto repeated = vt.make(input);
            assert(tr.root == repeated.root && tr.vertices == repeated.vertices && tr.parent == repeated.parent);
        }
    }
    AuxTree empty(0);
    empty.build();
    assert(empty.make({}).root == -1);
    const AuxTree empty_graph(vector<vector<int>>{});
    assert(empty_graph.make({}).vertices.empty());

    int n = 200000;
    AuxTree path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    path.build(n - 1);
    const auto saved = path.make({0, n / 2, n - 1, 0});
    path.build(n / 2);
    auto current = path.make({0, n - 1});
    assert(current.vertices == vector<int>({n / 2, 0, n - 1}));
    assert(current.parent == vector<int>({-1, n / 2, n / 2}));
    assert(saved.vertices == vector<int>({n - 1, n / 2, 0}));
    assert(saved.parent == vector<int>({-1, n - 1, n / 2}));
}

int main() {
    check_all_small_trees();
    check_binary_tree();
    self_check();
}
