#ifndef FIRIEXP_LIBRARY_TREE_TREE_ISOMORPHISM_CPP
#define FIRIEXP_LIBRARY_TREE_TREE_ISOMORPHISM_CPP

#include "tree_center.cpp"
#include "tree_hash.cpp"

struct TreeIsomorphismResult {
    bool exists;
    vector<int> mapping;
};

namespace tree_isomorphism_detail {
struct RootedTree {
    vector<int> order, label, offset, child;

    RootedTree(const vector<vector<int>> &g, int root, int other = -1)
        : offset(g.size() + 1) {
        int n = g.size();
        for (int v = 0; v < n; ++v) {
            int count = g[v].size() - (v != root || other != -1);
            offset[v + 1] = offset[v] + count;
        }
        child.resize(offset[n]);
        vector<int> parent(n, -1);
        order.reserve(n);
        order.push_back(root);
        if (other != -1) {
            parent[root] = other;
            parent[other] = root;
            order.push_back(other);
        }
        for (int i = 0; i < n; ++i) {
            int v = order[i], pos = offset[v];
            for (int u : g[v]) if (u != parent[v]) {
                parent[u] = v;
                child[pos++] = u;
                order.push_back(u);
            }
        }
    }

    RootedTree(const vector<vector<int>> &g, int root, map<vector<int>, int> &ids, int other = -1)
        : RootedTree(g, root, other) {
        label.resize(g.size());
        for (int i = (int)order.size() - 1; i >= 0; --i) {
            int v = order[i];
            auto first = child.begin() + offset[v], last = child.begin() + offset[v + 1];
            sort(first, last, [&](int a, int b) { return label[a] < label[b]; });
            vector<int> key;
            key.reserve(last - first);
            for (auto it = first; it != last; ++it) key.push_back(label[*it]);
            label[v] = ids.try_emplace(std::move(key), (int)ids.size()).first->second;
        }
    }
};

vector<unsigned> classify(RootedTree &a, RootedTree &b) {
    unsigned n = a.order.size();
    vector<unsigned> parent(2 * n), remaining(2 * n), label;
    for (unsigned v = 0; v < 2 * n; ++v) parent[v] = v;
    auto prepare = [&](const RootedTree &tree, unsigned base) {
        for (unsigned v = 0; v < n; ++v) {
            remaining[base + v] = tree.offset[v + 1] - tree.offset[v];
            for (int i = tree.offset[v]; i < tree.offset[v + 1]; ++i) {
                parent[base + tree.child[i]] = base + v;
            }
        }
    };
    prepare(a, 0);
    prepare(b, n);
    tree_hash_detail::classify(parent, remaining, label, [&](unsigned p, unsigned v, unsigned pos) {
        RootedTree &tree = p < n ? a : b;
        unsigned base = p < n ? 0 : n;
        tree.child[tree.offset[p - base] + pos] = v - base;
    });
    return label;
}

TreeIsomorphismResult restore(const RootedTree &a, const RootedTree &b, vector<int> mapping) {
    for (int v : a.order) {
        int w = mapping[v];
        for (int i = a.offset[v], j = b.offset[w]; i < a.offset[v + 1]; ++i, ++j) {
            mapping[a.child[i]] = b.child[j];
        }
    }
    return {true, std::move(mapping)};
}
}

TreeIsomorphismResult rooted_tree_isomorphism(const vector<vector<int>> &g,
        const vector<vector<int>> &h, int root_g, int root_h) {
    if (g.size() != h.size()) return {false, {}};
    if (g.empty()) return {true, {}};
    tree_isomorphism_detail::RootedTree a(g, root_g), b(h, root_h);
    auto label = tree_isomorphism_detail::classify(a, b);
    if (label[root_g] != label[g.size() + root_h]) return {false, {}};
    vector<int> mapping(g.size());
    mapping[root_g] = root_h;
    return tree_isomorphism_detail::restore(a, b, std::move(mapping));
}

TreeIsomorphismResult tree_isomorphism(const vector<vector<int>> &g,
        const vector<vector<int>> &h) {
    if (g.size() != h.size()) return {false, {}};
    if (g.empty()) return {true, {}};
    auto centers_g = tree_center(g).second;
    auto centers_h = tree_center(h).second;
    if (centers_g.size() != centers_h.size()) return {false, {}};
    if (centers_g.size() == 1) return rooted_tree_isomorphism(g, h, centers_g[0], centers_h[0]);
    tree_isomorphism_detail::RootedTree a(g, centers_g[0], centers_g[1]);
    tree_isomorphism_detail::RootedTree b(h, centers_h[0], centers_h[1]);
    auto label = tree_isomorphism_detail::classify(a, b);
    if (label[centers_g[0]] != label[g.size() + centers_h[0]]) swap(centers_h[0], centers_h[1]);
    if (label[centers_g[0]] != label[g.size() + centers_h[0]]
        || label[centers_g[1]] != label[g.size() + centers_h[1]]) return {false, {}};
    vector<int> mapping(g.size());
    for (int i = 0; i < 2; ++i) mapping[centers_g[i]] = centers_h[i];
    return tree_isomorphism_detail::restore(a, b, std::move(mapping));
}

#endif

/**
 * @brief 木の同型判定と頂点対応
 */
