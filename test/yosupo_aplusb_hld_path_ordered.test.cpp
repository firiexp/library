#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/path/hld.cpp"

inline vector<int> parents(const vector<vector<int>> &g, int root) {
    vector<int> p(g.size(), -1), q{root};
    p[root] = root;
    for (int i = 0; i < (int)q.size(); ++i) {
        for (int to : g[q[i]]) if (p[to] == -1) {
            p[to] = q[i];
            q.push_back(to);
        }
    }
    return p;
}

inline void check_tree(const vector<vector<int>> &g, vector<int> roots) {
    int n = g.size();
    HeavyLightDecomposition hld(g, roots);
    const auto &ordered = hld;
    vector<int> parent(n);
    for (int root : roots) {
        auto p = parents(g, root);
        for (int i = 0; i < n; ++i) if (p[i] != -1) {
            parent[i] = p[i];
            assert(ordered.component_root(i) == root);
        }
    }
    vector<vector<bool>> contains(n, vector<bool>(n));
    vector<int> size(n), heavy(n, -1);
    for (int v = 0; v < n; ++v) {
        for (int u = v; ; u = parent[u]) {
            contains[u][v] = true;
            ++size[u];
            if (u == parent[u]) break;
        }
    }
    for (int u = 0; u < n; ++u) {
        for (int v : g[u]) if (parent[v] == u) {
            if (heavy[u] == -1 || size[heavy[u]] < size[v]) heavy[u] = v;
        }
    }
    vector<long long> values[2] = {vector<long long>(n), vector<long long>(n)};
    vector<long long> expected_values[2] = {vector<long long>(n), vector<long long>(n)};
    for (int u = 0; u < n; ++u) {
        int h = u;
        while (heavy[parent[h]] == h) h = parent[h];
        assert(ordered.head(u) == h);
        auto chain = ordered.chain[ordered.id[u]];
        assert(chain.first == ordered.id[h]);
        assert(chain.up == (parent[h] == h ? -1 : ordered.id[parent[h]]));
        assert(ordered.edge_index(u) == (u == parent[u] ? -1 : hld.id[u]));
        auto p = parents(g, u);
        for (int v = 0; v < n; ++v) {
            assert(ordered.is_ancestor(u, v) == contains[u][v]);
            int child = u == v ? -1 : parent[u] == v ? u : parent[v] == u ? v : -1;
            assert(ordered.edge_index(u, v) == (child == -1 ? -1 : hld.id[child]));
            auto check_jump = [&](int k, int expected) {
                assert(ordered.jump(u, v, k) == expected);
            };
            check_jump(INT_MIN, -1);
            check_jump(-1, -1);
            check_jump(INT_MAX, -1);
            if (p[v] == -1) {
                check_jump(0, -1);
                continue;
            }
            vector<int> path{v};
            while (path.back() != u) path.push_back(p[path.back()]);
            reverse(path.begin(), path.end());
            int length = (int)path.size() - 1;
            if (parent[v] == v) {
                for (auto [k, expected] : {pair{-1, -1}, {0, u}, {length, v}, {length + 1, -1}}) {
                    assert(ordered.ancestor(u, k) == expected);
                }
            }
            for (int k = 0; k <= length; ++k) check_jump(k, path[k]);
            check_jump(length + 1, -1);
            int up = 0;
            while (up < length && parent[path[up]] == path[up + 1]) ++up;
            assert(ordered.lca(u, v) == path[up]);
            assert(ordered.ancestor(u, up) == path[up]);
            assert(ordered.dist(u, v) == length);
            for (bool edge : {false, true}) {
                vector<int> expected;
                if (!edge) expected = path;
                else for (int i = 1; i < (int)path.size(); ++i) {
                    int a = path[i - 1], b = path[i];
                    expected.push_back(parent[a] == b ? a : b);
                }
                vector<int> covered;
                ordered.path(u, v, [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n);
                    covered.insert(covered.end(), hld.id_inv.begin() + l, hld.id_inv.begin() + r);
                }, edge);
                auto sorted = expected;
                sort(sorted.begin(), sorted.end());
                sort(covered.begin(), covered.end());
                assert(covered == sorted);
                auto count_range = [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n);
                    return r - l;
                };
                auto combine = [&](int a, int b) {
                    assert(!expected.empty());
                    return a + b;
                };
                assert(ordered.path_query(u, v, 0, count_range, combine, edge) == (int)expected.size());
                vector<int> actual;
                string text, expected_text;
                int offset = 0;
                long long first = u - v, step = v % 5 - 2;
                ordered.path_ordered(u, v, [&](int l, int r, bool reversed) {
                    assert(0 <= l && l < r && r <= n);
                    for (int i = 0; i < r - l; ++i) {
                        int vertex = hld.id_inv[reversed ? r - 1 - i : l + i];
                        actual.push_back(vertex);
                        text += to_string(vertex) + ",";
                    }
                    for (int i = l; i < r; ++i) {
                        int k = offset + (reversed ? r - 1 - i : i - l);
                        values[edge][i] += first + step * k;
                    }
                    offset += r - l;
                }, edge);
                for (int i = 0; i < (int)expected.size(); ++i) {
                    expected_text += to_string(expected[i]) + ",";
                    expected_values[edge][hld.id[expected[i]]] += first + step * i;
                }
                assert(actual == expected && text == expected_text);
                assert(offset == (int)expected.size());
                assert(values[edge] == expected_values[edge]);
                auto ql = [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n);
                    string result;
                    for (int i = l; i < r; ++i) result += to_string(hld.id_inv[i]) + ",";
                    return result;
                };
                auto qr = [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n);
                    string result;
                    for (int i = r; i-- > l;) result += to_string(hld.id_inv[i]) + ",";
                    return result;
                };
                assert(ordered.path_query_ordered(u, v, string(), ql, qr,
                    [&](const string &a, const string &b) { assert(!expected.empty()); return a + b; }, edge) == text);
            }
        }
    }
}

inline void check_binary() {
    constexpr int n = (1 << 17) - 1;
    HeavyLightDecomposition hld(n);
    for (int i = 1; i < n; ++i) hld.add_edge((i - 1) / 2, i);
    hld.build();
    for (int a : {0, 3 * (1 << 15) - 2}) {
        for (bool rev : {false, true}) for (bool edge : {false, true}) {
            int u = a, v = n - 1;
            if (rev) swap(u, v);
            vector<int> expected, actual;
            for (int i = u; i; i = (i - 1) / 2) expected.push_back(i);
            if (!edge) expected.push_back(0);
            int mid = expected.size();
            for (int i = v; i; i = (i - 1) / 2) expected.push_back(i);
            reverse(expected.begin() + mid, expected.end());
            int calls = 0;
            hld.path_ordered(u, v, [&](int l, int r, bool back) {
                ++calls;
                assert(0 <= l && l < r && r <= n);
                for (int i = 0; i < r - l; ++i)
                    actual.push_back(hld.id_inv[back ? r - 1 - i : l + i]);
            }, edge);
            assert(calls >= 16 && actual == expected);
        }
    }
}

inline void self_check() {
    check_binary();
    check_tree({}, {});
    check_tree({{}}, {0});
    check_tree({{1}, {0}, {3, 4}, {2}, {2}, {}}, {1, 3, 5});
    mt19937 random(194);
    for (int tc = 0; tc < 60; ++tc) {
        int n = 2 + random() % 25;
        vector<vector<int>> g(n);
        for (int i = 1; i < n; ++i) {
            int p = tc % 4 == 0 ? i - 1 : tc % 4 == 1 ? 0 : tc % 4 == 2 ? (i - 1) / 2 : random() % i;
            g[p].push_back(i);
            g[i].push_back(p);
        }
        for (auto &adj : g) shuffle(adj.begin(), adj.end(), random);
        check_tree(g, {0});
        check_tree(g, {int(random() % n)});
    }
    int n = 200000;
    HeavyLightDecomposition path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    path.build();
    int size = 0;
    path.path_ordered(n - 1, 0, [&](int l, int r, bool reversed) {
        assert(reversed && l == 0 && r == n);
        size += r - l;
    });
    assert(size == n);
    HeavyLightDecomposition star(n);
    for (int i = 1; i < n; ++i) star.add_edge(i, 0);
    star.build();
    assert(star.head(1) == 0 && star.head(n - 1) == n - 1);
    assert(star.jump(n - 1, n - 2, 1) == 0);
    star.build(n - 1);
    assert(star.component_root(1) == n - 1 && star.is_ancestor(n - 1, 0));
    assert(star.head(1) == n - 1 && star.jump(1, n - 1, 2) == n - 1);
}

int main() {
    self_check();
}
