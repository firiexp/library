#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/dynamic_tree/euler_tour_tree.cpp"
#include "../tree/dynamic_tree/euler_tour_tree.cpp"

inline vector<int> component(const vector<vector<bool>> &adj, int v, int p = -1) {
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

inline void check_storage(const EulerTourTree &t, const vector<long long> &values) {
    using U = EulerTourTree::U;
    int n = t.n, m = t.edges.size(), size = t.nodes.size();
    assert(n == (int)values.size() && m <= max(0, n - 1));
    assert(t.value.size() == size_t(n) + 1 && t.value.back() == 0);
    assert((int)t.owner.size() == n + 2 * m);
    vector<bool> seen(n + 2 * m), listed(m), used(size);
    for (int id = t.free_edge; id >= 0; id = t.edges[id].next) {
        assert(id < m && !listed[id]);
        listed[id] = true;
        seen[n + 2 * id] = seen[n + 2 * id + 1] = true;
    }
    for (int i = 0; i < (int)t.head.size(); ++i) {
        for (int id = t.head[i]; id >= 0; id = t.edges[id].next) {
            assert(id < m && !listed[id]);
            auto &e = t.edges[id];
            assert(0 <= e.a && e.a < e.b && e.b < n);
            assert(int((((U)e.a << 32 | unsigned(e.b)) * t.salt) >> t.shift_bits) == i);
            listed[id] = true;
        }
    }
    assert(count(listed.begin(), listed.end(), true) == m);
    auto tour = [&](const vector<int> &a) {
        assert(!a.empty());
        int start = -1, last = -1;
        for (int i : a) {
            assert(i >= 0 && i < n + 2 * m && !seen[i]);
            seen[i] = true;
            int u = i, v = i;
            if (i >= n) {
                auto e = t.edges[(i - n) / 2];
                u = e.a;
                v = e.b;
                if ((i - n) % 2) swap(u, v);
            }
            if (start == -1) start = u;
            else assert(u == last);
            last = v;
        }
        assert(start == last);
    };
    if (!t.groups.empty()) {
        assert(t.pending_u < 0 && size == 1);
        for (int i = 0; i < n; ++i) {
            assert(t.get(i) == values[i]);
            int k = -t.groups[i];
            if (k <= 0) continue;
            if (k == 1) {
                assert(!t.owner[i]);
                seen[i] = true;
                continue;
            }
            vector<int> a;
            int v = i;
            for (int j = 0; j < 3 * k - 2; ++j) {
                a.push_back(v);
                v = t.owner[v];
            }
            assert(v == i);
            tour(a);
        }
    } else {
        for (int i = 0; i < n; ++i) if (!t.owner[i]) {
            assert(t.value[i] == U(values[i]));
            seen[i] = true;
        }
        for (int d : {0, 1}) {
            for (int i = t.free_head[d]; i; i = t.nodes[i].parent) {
                assert(i > 0 && i < size && i % 2 == d && !used[i]);
                used[i] = true;
            }
        }
        assert(int(t.blocks.size()) == t.next_id[1] / 2);
        auto collect = [&](auto &self, int i, int p, U pending, vector<int> &a) -> void {
            assert(i > 0 && i < size && !used[i]);
            used[i] = true;
            const auto &x = t.nodes[i];
            assert(x.parent == p);
            int count = 0;
            U sum = 0;
            if (i & 1) {
                assert(x.len >= (p ? t.width / 2 : 1) && x.len <= t.width && x.height == 1);
                for (int j = 0; j < x.len; ++j) {
                    int id = t.blocks[i >> 1].a[j];
                    assert(t.owner[id] == i);
                    a.push_back(id);
                    if (id < n) {
                        ++count;
                        sum += t.value[id];
                        assert(t.value[id] + x.lazy + pending == U(values[id]));
                    }
                }
            } else {
                assert(x.len == 0);
                for (int k : x.c) {
                    self(self, k, i, pending + x.lazy, a);
                    count += t.nodes[k].count;
                    sum += t.nodes[k].sum;
                }
                int l = t.nodes[x.c[0]].height, r = t.nodes[x.c[1]].height;
                assert(abs(l - r) <= 1 && x.height == 1 + max(l, r));
            }
            assert(count == x.count && sum + count * x.lazy == x.sum);
        };
        for (int i = 1; i < size; ++i) {
            if (i >= t.next_id[i & 1] || used[i] || t.nodes[i].parent) continue;
            vector<int> a;
            collect(collect, i, 0, 0, a);
            assert((int)a.size() == 3 * t.nodes[i].count - 2);
            tour(a);
        }
        for (int i = 1; i < size; ++i) if (i < t.next_id[i & 1]) assert(used[i]);
        if (t.pending_u >= 0) {
            auto root = [&](int u) {
                int i = t.owner[u];
                if (!i) return ~u;
                while (t.nodes[i].parent) i = t.nodes[i].parent;
                return i;
            };
            assert(t.pending_u < t.pending_v && root(t.pending_u) != root(t.pending_v));
        }
    }
    assert(count(seen.begin(), seen.end(), true) == (int)seen.size());
}

inline void link_edge(EulerTourTree &tree, int u, int v) {
    bool ok = tree.link(u, v);
    assert(ok);
}

inline void cut_edge(EulerTourTree &tree, int u, int v) {
    bool ok = tree.cut(u, v);
    assert(ok);
}

inline void random_forest(int n, mt19937 &rng) {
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

inline void subtree_info_regression() {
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
    size_t storage = tree.owner.size();
    cut_edge(tree, 2, 1);
    check(2, -1, 1, 13);
    link_edge(tree, 4, 2);
    assert(tree.owner.size() == storage && tree.pending_u == 2);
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

inline void subtree_access_order() {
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

inline void wide_additions() {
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

inline void long_path() {
    int n = 200000, k = n / 2;
    EulerTourTree tree(vector<long long>(n, 1));
    for (int v = 1; v < n; ++v) link_edge(tree, v - 1, v);
    size_t size = tree.owner.size();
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
        assert(tree.free_edge != -1 && tree.edges[tree.free_edge].next == -1);
        if (step % 2) link_edge(tree, k, k - 1);
        else link_edge(tree, k - 1, k);
        assert(tree.owner.size() == size && tree.pending_u == k - 1);
    }
    assert(tree.subtree_sum(k, k - 1) == (n - k) * right);
    assert(tree.subtree_sum(k - 1, k) == k * left);
    vector<long long> values(n, right);
    fill(values.begin(), values.begin() + k, left);
    check_storage(tree, values);
}

inline void paired_components(int n, bool early) {
    vector<long long> a(n);
    iota(a.begin(), a.end(), -1000);
    EulerTourTree t(a);
    if (early) {
        auto x = t.subtree_info(0, -1);
        assert(x.size == 1 && x.sum == -1000);
    }
    for (int i = 0; i < n; i += 2) link_edge(t, i, i + 1);
    check_storage(t, a);
    for (int i = 0; i < n; i += 2) {
        t.subtree_add(i + 1, i, 1);
        ++a[i + 1];
    }
    check_storage(t, a);
    for (int round = 0; round < 4; ++round) {
        for (int i = 2; i < n; i += 2) link_edge(t, i - 1, i);
        t.subtree_add(0, -1, -round);
        for (auto &v : a) v -= round;
        check_storage(t, a);
        for (int i = 2; i < n; i += 2) cut_edge(t, i, i - 1);
        check_storage(t, a);
    }
    for (int i = 0; i < n; i += 2) cut_edge(t, i + 1, i);
    check_storage(t, a);
}

int main() {
    paired_components(22000, false);
    paired_components(22000, true);
    EulerTourTree empty(vector<long long>{});
    check_storage(empty, {});
    wide_additions();
    subtree_info_regression();
    subtree_access_order();
    for (unsigned seed : {1u, 314159u, 271828u}) {
        mt19937 rng(seed);
        for (int n : {1, 2, 3, 8, 17, 32, 97}) {
            for (int repeat = 0; repeat < (n > 32 ? 1 : 5); ++repeat) random_forest(n, rng);
        }
    }
    long_path();
}
