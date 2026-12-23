#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_NEAREST_ACTIVE_VERTEX_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_NEAREST_ACTIVE_VERTEX_CPP

#include "../subtree/static_top_tree.cpp"
#include "../../datastructure/ordered_set/fast_set.cpp"

class NearestActiveVertex {
    using Best = pair<int, int>;
    static constexpr Best none{numeric_limits<int>::max(), -1};

    static Best shift(Best x, int d) {
        if (x.second >= 0) x.first += d;
        return x;
    }

    struct DP {
        using Value = Best;
        using Point = Best;
        struct Path {
            Best top, bottom;
            int length;
            bool operator==(const Path &other) const {
                return top == other.top && bottom == other.bottom && length == other.length;
            }
        };
        static Path vertex(Best x) { return {x, x, 1}; }
        static Path add_vertex(Point branches, Best x) { return vertex(min(branches, x)); }
        static Point add_edge(Path path) { return shift(path.top, 1); }
        static Point rake(Point a, Point b) { return min(a, b); }
        static Path compress(Path a, Path b) {
            return {min(a.top, shift(b.top, a.length)),
                    min(b.bottom, shift(a.bottom, b.length)), a.length + b.length};
        }
    };

    struct Tree : StaticTopTree<DP> {
        struct Jump {
            int node = -1, up = 0, down = 0, parent = -1;
        };
        using Jumps = array<Jump, 2>;
        vector<int> parent;
        vector<Jumps> jumps;

        explicit Tree(const HeavyLightDecomposition &hld)
            : StaticTopTree(hld, vector<Best>(hld.n, none)), parent(hld.n) {
            for (int v = 0; v < hld.n; ++v) parent[v] = hld.par[hld.head(v)];
            int wide = hld.n / 16;
            build_jumps(hld, 0, wide);
            if (!jumps.empty()) build_jumps(hld, 1, min(64, wide / 8));
        }

        void build_jumps(const HeavyLightDecomposition &hld, int level, int limit) {
            if (limit < 2) return;
            for (int i = 0; i < hld.n; ) {
                int v = hld.id_inv[i], p = parent[v];
                int first = hld.chain[i].first;
                assert(p < 0 || hld.id[p] < first);
                if (!jumps.empty() && p >= 0 && jumps[p][level].node >= 0) {
                    int d = i - first + 1;
                    jumps[v][level] = jumps[p][level];
                    jumps[v][level].up += d;
                    jumps[v][level].down += d;
                    ++i;
                    continue;
                }
                auto weight = [&](int node) {
                    int j = i + path(node).length;
                    int total = hld.sub_size[v];
                    if (j < hld.n && hld.chain[j].first == first) total -= hld.sub_size[hld.id_inv[j]];
                    return total;
                };
                int node = vertex_path(v);
                while (path_parent(node) >= 0) {
                    int next = path_parent(node);
                    if (path_children(next).first != node || weight(next) > limit) break;
                    node = next;
                }
                int len = path(node).length;
                int size = weight(node);
                if (1 < size && size <= limit) {
                    if (jumps.empty()) jumps = vector<Jumps>(hld.n);
                    for (int j = 0; j < len; ++j)
                        jumps[hld.id_inv[i + j]][level] = {node, j, len - 1 - j, p};
                }
                i += len;
            }
        }

        void set_best(int v, Best value) {
            set_until_equal(v, value, equal_to<>{});
        }

        Best nearest(int v) const {
            int up = 0, down = 0;
            int next = parent[v], i = vertex_path(v);
            if (!jumps.empty()) {
                for (const auto &j : jumps[v]) {
                    if (j.node < 0 || path(j.node).top.second >= 0) continue;
                    i = j.node;
                    up = j.up;
                    down = j.down;
                    next = j.parent;
                    break;
                }
            }
            Best best = path(i).top;
            while (min(up, down) < best.first) {
                int p = path_parent(i);
                if (p < 0) {
                    if (next < 0 || up >= best.first) break;
                    i = vertex_path(next);
                    next = parent[next];
                    ++up;
                    down = up;
                    best = min(best, shift(path(i).top, up));
                } else {
                    auto [a, b] = path_children(p);
                    if (i == a) {
                        best = min(best, shift(path(b).top, down + 1));
                        down += path(b).length;
                    } else {
                        best = min(best, shift(path(a).bottom, up + 1));
                        up += path(a).length;
                    }
                    i = p;
                }
            }
            return best;
        }
    };

    struct Answers {
        vector<int> slot;
        vector<pair<int, Best>> entries;
        int used = 0;

        void build(int n) {
            slot.assign(n, -1);
            entries.resize(n);
        }

        void clear() { used = 0; }

        Best get(const Tree &tree, int v) {
            int &i = slot[v];
            if (0 <= i && i < used && entries[i].first == v) return entries[i].second;
            auto result = tree.nearest(v);
            assert(used < int(entries.size()));
            i = used++;
            entries[i] = {v, result};
            return result;
        }
    };

    struct Member {
        int node = -1, leaf = -1;
        bool is_leaf() const { return leaf >= 0; }
    };

    optional<Tree> tree;
    mutable Answers answers;
    vector<Member> group;
    vector<int> center, start, leaves;
    FastSet enabled_leaves{0};
    vector<char> active;
    int count = 0;

    void build_groups(const vector<vector<int>> &g, int leaf_count) {
        int n = g.size(), k = n - leaf_count;
        group.resize(n);
        answers.build(k);
        center.reserve(k);
        for (int v = 0; v < n; ++v) {
            if (g[v].size() == 1) continue;
            group[v].node = center.size();
            center.push_back(v);
        }
        start.assign(k + 1, 0);
        for (int v = 0; v < n; ++v) {
            if (g[v].size() != 1) continue;
            group[v].node = group[g[v][0]].node;
            ++start[group[v].node + 1];
        }
        partial_sum(start.begin(), start.end(), start.begin());
        vector<int> cursor = start;
        leaves.resize(leaf_count);
        for (int v = 0; v < n; ++v) {
            if (g[v].size() != 1) continue;
            int i = cursor[group[v].node]++;
            group[v].leaf = i;
            leaves[i] = v;
        }
        enabled_leaves = FastSet(leaf_count);
        HeavyLightDecomposition hld(k);
        for (int v : center) {
            for (int u : g[v]) if (u < v && !group[u].is_leaf())
                hld.add_edge(group[v].node, group[u].node);
        }
        hld.build();
        tree.emplace(hld);
    }

    Best best_in_group(int p) const {
        if (active[center[p]]) return {0, center[p]};
        if (start[p] == start[p + 1]) return none;
        int i = enabled_leaves.next(start[p]);
        return i >= 0 && i < start[p + 1] ? Best{1, leaves[i]} : none;
    }

public:
    explicit NearestActiveVertex(const vector<vector<int>> &g) {
        if (g.empty()) return;
        assert(g.size() <= size_t(numeric_limits<int>::max()) / 3);
        active.assign(g.size(), false);
        int leaf_count = count_if(g.begin(), g.end(), [](const auto &row) { return row.size() == 1; });
        if (g.size() > 2 && size_t(leaf_count) * 4 >= g.size()) {
            build_groups(g, leaf_count);
            return;
        }
        HeavyLightDecomposition hld(g);
        hld.build();
        tree.emplace(hld);
    }

    void set_active(int v, bool enabled) {
        assert(0 <= v && size_t(v) < active.size());
        if (active[v] == enabled) return;
        active[v] = enabled;
        count += enabled ? 1 : -1;
        if (group.empty()) {
            tree->set_best(v, enabled ? Best{0, v} : none);
            return;
        }
        answers.clear();
        const auto &where = group[v];
        if (where.is_leaf()) {
            if (enabled) enabled_leaves.insert(where.leaf);
            else enabled_leaves.erase(where.leaf);
            if (active[center[where.node]]) return;
        }
        tree->set_best(where.node, best_in_group(where.node));
    }

    pair<int, int> nearest(int v) const {
        assert(0 <= v && size_t(v) < active.size());
        if (!count) return {-1, -1};
        if (active[v]) return {0, v};
        if (group.empty()) return tree->nearest(v);
        const auto &where = group[v];
        return shift(answers.get(*tree, where.node), where.is_leaf());
    }
};

#endif

/**
 * @brief 木の最近傍有効頂点
 */
