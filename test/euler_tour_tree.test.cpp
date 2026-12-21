#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/dynamic_tree/euler_tour_tree.cpp"
#include "../tree/dynamic_tree/euler_tour_tree.cpp"

vector<int> component(const vector<vector<bool>> &adj, int v, int p = -1) {
    vector<bool> seen(adj.size());
    vector<int> result{v};
    seen[v] = true;
    if (p != -1) seen[p] = true;
    for (int i = 0; i < (int)result.size(); ++i) {
        for (int u = 0; u < (int)adj.size(); ++u) {
            if (!adj[result[i]][u] || seen[u]) continue;
            seen[u] = true;
            result.push_back(u);
        }
    }
    return result;
}

void check_storage(const EulerTourTree &tree, const vector<long long> &values) {
    int n = tree.n, size = tree.nodes.size();
    assert(size <= max(n, 3 * n - 2) && n == (int)values.size());
    vector<bool> seen(size);
    int pairs = 0;
    for (int v = tree.free_head; v != -1; v = tree.nodes[v].child[0]) {
        assert(n <= v && (v - n) % 2 == 0 && v + 1 < size && !seen[v]);
        seen[v] = seen[v + 1] = true;
        ++pairs;
    }
    assert(size == n + 2 * ((int)tree.edges.size() + pairs));
    vector<pair<int, unsigned long long>> stack;
    for (int v = 0; v < size; ++v) {
        if (!seen[v] && tree.nodes[v].parent == -1) stack.emplace_back(v, 0);
    }
    while (!stack.empty()) {
        auto [v, pending] = stack.back();
        stack.pop_back();
        assert(!seen[v]);
        seen[v] = true;
        const auto &node = tree.nodes[v];
        int count = v < n;
        unsigned long long sum = v < n ? values[v] - pending : 0;
        for (int child : {node.child[0], node.child[1]}) {
            if (child == -1) continue;
            const auto &c = tree.nodes[child];
            assert(c.parent == v);
            count += c.count;
            sum += c.sum + node.lazy * c.count;
            stack.emplace_back(child, pending + node.lazy);
        }
        assert(count == node.count && sum == node.sum);
    }
    assert(all_of(seen.begin(), seen.end(), [](bool value) { return value; }));
}

void link_edge(EulerTourTree &tree, int u, int v) {
    bool ok = tree.link(u, v);
    assert(ok);
}

void cut_edge(EulerTourTree &tree, int u, int v) {
    bool ok = tree.cut(u, v);
    assert(ok);
}

void random_forest(int n, mt19937 &rng) {
    vector<long long> value(n);
    for (auto &x : value) x = (int)(rng() % 201) - 100;
    EulerTourTree tree(value);
    vector<vector<bool>> adj(n, vector<bool>(n));
    for (int v = 1; v < n; ++v) {
        int p = rng() % v;
        link_edge(tree, v, p);
        adj[v][p] = adj[p][v] = true;
    }
    auto add_edge = [&](int u, int v) {
        auto side = component(adj, u);
        bool valid = find(side.begin(), side.end(), v) == side.end();
        bool linked = tree.link(u, v);
        assert(linked == valid);
        if (valid) adj[u][v] = adj[v][u] = true;
    };
    auto remove_edge = [&](int u, int v) {
        bool cut = tree.cut(u, v);
        assert(cut == adj[u][v]);
        adj[u][v] = adj[v][u] = false;
    };
    auto check_sum = [&](int v, int p) {
        long long expected = 0;
        auto vertices = component(adj, v, p);
        for (int u : vertices) expected += value[u];
        auto info = tree.subtree_info(v, p);
        assert(info.size == (int)vertices.size() && info.sum == expected);
        assert(tree.subtree_sum(v, p) == expected);
    };
    for (int step = 0; step < 1000; ++step) {
        int v = rng() % n, u = rng() % n, p = -1;
        vector<int> neighbors;
        vector<pair<int, int>> edges;
        for (int a = 0; a < n; ++a) {
            if (adj[v][a]) neighbors.push_back(a);
            for (int b = a + 1; b < n; ++b) {
                if (adj[a][b]) edges.emplace_back(a, b);
            }
        }
        if (!neighbors.empty() && rng() % 4) p = neighbors[rng() % neighbors.size()];
        long long delta = (int)(rng() % 101) - 50;
        int operation = rng() % 10;
        if (operation <= 1) {
            add_edge(u, v);
        } else if (operation == 2) {
            if (!edges.empty() && rng() % 2) tie(u, v) = edges[rng() % edges.size()];
            remove_edge(u, v);
        } else if (operation == 3 && !edges.empty()) {
            tie(u, v) = edges[rng() % edges.size()];
            if (rng() % 2) swap(u, v);
            remove_edge(u, v);
            auto a = component(adj, u), b = component(adj, v);
            add_edge(a[rng() % a.size()], b[rng() % b.size()]);
        } else if (operation <= 5) {
            tree.subtree_add(v, p, delta);
            for (int x : component(adj, v, p)) value[x] += delta;
        } else if (operation == 6) {
            tree.vertex_add(v, delta);
            value[v] += delta;
        } else if (operation == 7) {
            check_sum(v, p);
        } else if (operation == 8) {
            auto side = component(adj, u);
            assert(tree.connected(u, v) == (find(side.begin(), side.end(), v) != side.end()));
        } else {
            assert(tree.get(v) == value[v]);
        }
        if (step % 17 == 0) {
            check_storage(tree, value);
            for (int x = 0; x < n; ++x) {
                assert(tree.get(x) == value[x]);
                check_sum(x, -1);
            }
            for (auto [a, b] : edges) {
                if (!adj[a][b]) continue;
                check_sum(a, b);
                check_sum(b, a);
            }
        }
    }
    for (int v = 0; v < n; ++v) assert(tree.get(v) == value[v]);
    check_storage(tree, value);
}

void subtree_info_regression() {
    vector<long long> values{1, 2, 3, 4, 5};
    EulerTourTree tree(values);
    auto check = [&](int v, int p, int size, long long sum) {
        auto info = tree.subtree_info(v, p);
        assert(info.size == size && info.sum == sum);
        assert(tree.subtree_sum(v, p) == sum);
        check_storage(tree, values);
    };
    check(4, -1, 1, 5);
    link_edge(tree, 0, 1);
    link_edge(tree, 1, 2);
    link_edge(tree, 1, 3);
    check(1, 0, 3, 9);
    check(0, 1, 1, 1);
    tree.subtree_add(1, 0, 10);
    values = {1, 12, 13, 14, 5};
    check(1, 0, 3, 39);
    check(0, -1, 4, 40);
    size_t storage = tree.nodes.size();
    cut_edge(tree, 2, 1);
    check(2, -1, 1, 13);
    link_edge(tree, 4, 2);
    assert(tree.nodes.size() == storage && tree.free_head == -1);
    check(4, -1, 2, 18);
    tree.subtree_add(2, 4, -3);
    tree.vertex_add(4, 7);
    values = {1, 12, 10, 14, 12};
    check(2, 4, 1, 10);
    check(4, 2, 1, 12);
    assert(tree.get(2) == 10 && tree.get(4) == 12);
    assert(!tree.connected(0, 2) && tree.connected(2, 4));
    link_edge(tree, 1, 2);
    check(1, 0, 4, 48);
    check(4, -1, 5, 49);
}

void subtree_access_order() {
    vector<long long> values{2, -4, 8, 16, -32, 64, -128};
    int n = (int)values.size();
    EulerTourTree tree(values);
    vector<vector<bool>> adj(n, vector<bool>(n));
    auto link = [&](int u, int v) {
        bool linked = tree.link(u, v);
        assert(linked);
        adj[u][v] = adj[v][u] = true;
    };
    auto cut = [&](int u, int v) {
        bool removed = tree.cut(u, v);
        assert(removed);
        adj[u][v] = adj[v][u] = false;
    };
    link(1, 0);
    link(2, 1);
    link(1, 3);
    link(4, 5);
    link(6, 5);
    for (int step = 0; step < 48; ++step) {
        int a = step % 4, b = 4 + step % 3;
        if (step % 2) link(a, b);
        else link(b, a);
        for (auto [v, p] : {pair{a, b}, pair{b, a}}) {
            auto side = component(adj, v, p);
            long long expected = 0;
            for (int u : side) expected += values[u];
            for (int order = 0; order < n; ++order) {
                int u = (3 * order + step) % n;
                assert(tree.get(u) == values[u]);
                auto info = tree.subtree_info(v, p);
                assert(info.size == (int)side.size() && info.sum == expected);
            }
            long long delta = step % 2 ? v + 1 : -v - 1;
            assert(tree.connected(p, v));
            tree.subtree_add(v, p, delta);
            for (int u : side) values[u] += delta;
            assert(tree.subtree_sum(v, p) == expected + delta * (int)side.size());
            check_storage(tree, values);
        }
        if (step % 2) cut(b, a);
        else cut(a, b);
        assert(!tree.connected(a, b));
        for (int u = 0; u < n; ++u) assert(tree.get(u) == values[u]);
        check_storage(tree, values);
    }
}

void wide_additions() {
    const auto hi = numeric_limits<long long>::max(), lo = numeric_limits<long long>::min();
    EulerTourTree single({hi});
    single.subtree_add(0, -1, lo);
    assert(single.get(0) == -1);
    bool linked = single.link(0, 0), removed = single.cut(0, 0);
    assert(!linked && !removed && single.subtree_sum(0, -1) == -1);

    EulerTourTree tree(vector<long long>(4, lo));
    link_edge(tree, 0, 1);
    link_edge(tree, 2, 1);
    link_edge(tree, 2, 3);
    tree.subtree_add(1, -1, hi);
    assert(tree.subtree_sum(0, -1) == -4);
    tree.subtree_add(2, 1, hi);
    tree.subtree_add(1, 2, -hi);
    check_storage(tree, {lo, lo, hi - 1, hi - 1});
    assert(tree.subtree_sum(2, -1) == -4);
    cut_edge(tree, 1, 2);
    assert(tree.get(1) == lo && tree.get(3) == hi - 1);
    link_edge(tree, 0, 3);
    assert(tree.subtree_sum(0, 1) == hi - 3);
    tree.vertex_add(1, hi);
    assert(tree.subtree_sum(1, -1) == hi - 4);
    check_storage(tree, {lo, -1, hi - 1, hi - 1});
}

void long_path() {
    int n = 200000, k = n / 2;
    EulerTourTree tree(vector<long long>(n, 1));
    for (int v = 1; v < n; ++v) link_edge(tree, v - 1, v);
    size_t size = tree.nodes.size();
    assert(size == 3 * (size_t)n - 2);
    long long left = 1, right = 1;
    for (int step = 0; step < 100000; ++step) {
        if (step % 2) {
            tree.subtree_add(k - 1, k, 2);
            left += 2;
        } else {
            tree.subtree_add(k, k - 1, 1);
            ++right;
        }
        if (step % 2) cut_edge(tree, k - 1, k);
        else cut_edge(tree, k, k - 1);
        assert(!tree.connected(0, n - 1));
        auto left_info = tree.subtree_info(0, -1);
        auto right_info = tree.subtree_info(n - 1, -1);
        assert(left_info.size == k && left_info.sum == k * left);
        assert(right_info.size == n - k && right_info.sum == (n - k) * right);
        assert(tree.subtree_sum(0, -1) == k * left);
        assert(tree.subtree_sum(n - 1, -1) == (n - k) * right);
        assert(tree.free_head != -1 && tree.nodes[tree.free_head].child[0] == -1);
        if (step % 2) link_edge(tree, k, k - 1);
        else link_edge(tree, k - 1, k);
        assert(tree.nodes.size() == size && tree.free_head == -1);
    }
    assert(tree.subtree_sum(k, k - 1) == (n - k) * right);
    assert(tree.subtree_sum(k - 1, k) == k * left);
    vector<long long> values(n, right);
    fill(values.begin(), values.begin() + k, left);
    check_storage(tree, values);
}

int main() {
    EulerTourTree empty(vector<long long>{});
    check_storage(empty, {});
    wide_additions();
    subtree_info_regression();
    subtree_access_order();
    for (unsigned seed : {1u, 314159u, 271828u}) {
        mt19937 rng(seed);
        for (int n : {1, 2, 3, 8, 17, 32}) {
            for (int repeat = 0; repeat < 5; ++repeat) random_forest(n, rng);
        }
    }
    long_path();
}
