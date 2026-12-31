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
    vector<unsigned> first, link, label;

    RootedPair(const vector<vector<int>> &g, const vector<vector<int>> &h,
            int root_g, int root_h, int other_g = -1, int other_h = -1)
        : n(g.size()), first(2 * n, 2 * n), link(2 * n) {
        vector<unsigned> remaining(2 * n);
        auto prepare = [&](const vector<vector<int>> &graph, unsigned base, int root, int other) {
            assert(0 <= root && unsigned(root) < n);
            for (unsigned v = 0; v < n; ++v) {
                unsigned x = 0;
                for (int u : graph[v]) x ^= base + u;
                link[base + v] = x;
                remaining[base + v] = graph[v].size() - (v != unsigned(root) || other != -1);
            }
            unsigned a = base + root;
            if (other == -1) link[a] ^= a;
            else {
                unsigned b = base + other;
                link[a] ^= a ^ b;
                link[b] ^= a ^ b;
            }
        };
        prepare(h, n, root_h, other_h);
        prepare(g, 0, root_g, other_g);
        tree_hash_detail::classify(link, remaining, label, [&](unsigned p, unsigned v, unsigned) {
            link[p] ^= v;
            link[v] = exchange(first[p], v);
        });
    }

    bool same(int v, int w) const {
        return label[v] == label[n + w];
    }

    TreeIsomorphismResult restore(int g0, int h0, int g1 = -1, int h1 = -1) {
        vector<int> mapping(n);
        auto &order = label;
        unsigned size = 1;
        mapping[g0] = h0;
        order[0] = g0;
        if (g1 != -1) {
            mapping[g1] = h1;
            order[size++] = g1;
        }
        for (unsigned k = 0; k < size; ++k) {
            unsigned v = order[k], w = n + mapping[v];
            for (unsigned i = first[v], j = first[w]; i != 2 * n; i = link[i], j = link[j]) {
                assert(i < n && n <= j && j < 2 * n);
                mapping[i] = j - n;
                order[size++] = i;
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
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    tree_isomorphism_detail::RootedPair trees(g, h, root_g, root_h);
    if (!trees.same(root_g, root_h)) return {false, {}};
    return trees.restore(root_g, root_h);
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
    return trees.restore(centers_g[0], centers_h[0], centers_g[1], centers_h[1]);
}

#endif

/**
 * @brief 木の同型判定と頂点対応
 */
