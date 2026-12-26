#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_ISOMORPHISM_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_ISOMORPHISM_CPP

#include "tree_center.cpp"
#include "tree_hash.cpp"

struct TreeIsomorphismResult {
    bool exists;
    vector<int> mapping;
};

namespace tree_isomorphism_detail {
struct RootedPair {
    unsigned n;
    vector<unsigned> order, offset, child, label;

    RootedPair(const vector<vector<int>> &g, const vector<vector<int>> &h,
            int root_g, int root_h, int other_g = -1, int other_h = -1)
        : n(g.size()), offset(2 * n + 1) {
        vector<unsigned> parent(2 * n), remaining(2 * n);
        order.reserve(n);
        auto prepare = [&](const vector<vector<int>> &graph, unsigned base, int root, int other) {
            order.clear();
            order.push_back(base + root);
            parent[base + root] = base + root;
            if (other != -1) {
                order.push_back(base + other);
                parent[base + root] = base + other;
                parent[base + other] = base + root;
            }
            for (unsigned v = 0; v < n; ++v) {
                remaining[base + v] = graph[v].size() - (v != (unsigned)root || other != -1);
            }
            for (unsigned i = 0; i < order.size(); ++i) {
                unsigned v = order[i];
                for (unsigned u : graph[v - base]) if (base + u != parent[v]) {
                    parent[base + u] = v;
                    order.push_back(base + u);
                }
            }
            parent[base + root] = base + root;
            if (other != -1) parent[base + other] = base + other;
        };
        prepare(h, n, root_h, other_h);
        prepare(g, 0, root_g, other_g);
        partial_sum(remaining.begin(), remaining.end(), offset.begin() + 1);
        child.resize(offset.back());
        tree_hash_detail::classify(parent, remaining, label, [&](unsigned p, unsigned v, unsigned pos) {
            child[offset[p] + pos] = v;
        });
    }

    bool same(int v, int w) const {
        return label[v] == label[n + w];
    }

    TreeIsomorphismResult restore(vector<int> mapping) const {
        for (unsigned v : order) {
            unsigned w = n + mapping[v];
            for (unsigned i = offset[v], j = offset[w]; i < offset[v + 1]; ++i, ++j) {
                mapping[child[i]] = child[j] - n;
            }
        }
        return {true, std::move(mapping)};
    }
};
}

inline TreeIsomorphismResult rooted_tree_isomorphism(const vector<vector<int>> &g,
        const vector<vector<int>> &h, int root_g, int root_h) {
    if (g.size() != h.size()) return {false, {}};
    if (g.empty()) return {true, {}};
    tree_isomorphism_detail::RootedPair trees(g, h, root_g, root_h);
    if (!trees.same(root_g, root_h)) return {false, {}};
    vector<int> mapping(g.size());
    mapping[root_g] = root_h;
    return trees.restore(std::move(mapping));
}

inline TreeIsomorphismResult tree_isomorphism(const vector<vector<int>> &g,
        const vector<vector<int>> &h) {
    if (g.size() != h.size()) return {false, {}};
    if (g.empty()) return {true, {}};
    auto centers_g = tree_center(g).second;
    auto centers_h = tree_center(h).second;
    if (centers_g.size() != centers_h.size()) return {false, {}};
    if (centers_g.size() == 1) return rooted_tree_isomorphism(g, h, centers_g[0], centers_h[0]);
    tree_isomorphism_detail::RootedPair trees(g, h, centers_g[0], centers_h[0], centers_g[1], centers_h[1]);
    if (!trees.same(centers_g[0], centers_h[0])) swap(centers_h[0], centers_h[1]);
    if (!trees.same(centers_g[0], centers_h[0]) || !trees.same(centers_g[1], centers_h[1])) return {false, {}};
    vector<int> mapping(g.size());
    for (int i = 0; i < 2; ++i) mapping[centers_g[i]] = centers_h[i];
    return trees.restore(std::move(mapping));
}

#endif

/**
 * @brief 木の同型判定と頂点対応
 */
