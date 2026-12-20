#ifndef FIRIEXP_LIBRARY_TREE_PATH_VERTEX_ADD_PATH_SUM_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_VERTEX_ADD_PATH_SUM_CPP

#include "../../datastructure/segmenttree/binaryindexedtree.cpp"
#include "../subtree/subtree_ranges.cpp"
#include "schieber_vishkin.cpp"

template<class T>
class VertexAddPathSum {
    using Value = typename conditional_t<is_integral_v<T>, make_unsigned<T>, remove_cv<T>>::type;
    vector<int> in, out;
    vector<int> parent;
    SchieberVishkinLCA ancestor;
    BIT<Value> bit;
    vector<Value> weights;

    vector<int> build(const vector<pair<int, int>> &edges, int root) {
        int n = in.size();
        if (n == 1) {
            assert(root == 0 && edges.empty());
            out[0] = 1;
            return {};
        }
        auto ranges = subtree_ranges(n, edges, root);
        bool chain = true;
        for (int i = 0; i < n; ++i) {
            tie(in[i], out[i]) = ranges[i];
            chain &= out[i] == n;
        }
        if (chain) return {};
        vector<int> p(n, -1);
        for (auto [u, v] : edges) {
            int i = in[u], j = in[v];
            p[max(i, j)] = min(i, j);
        }
        return p;
    }

    vector<Value> differences(const vector<T> &values) const {
        int n = values.size();
        vector<Value> diff(n);
        for (int v = 0; v < n; ++v) {
            int l = in[v], r = out[v];
            diff[l] += values[v];
            if (r < n) diff[r] -= values[v];
        }
        return diff;
    }

public:
    VertexAddPathSum(const vector<pair<int, int>> &edges, const vector<T> &values, int root = 0)
        : in(values.size()), out(values.size()), parent(build(edges, root)),
          ancestor(parent), bit(differences(values)) {
        if (!parent.empty()) {
            weights.resize(values.size());
            for (int i = 0; i < bit.size(); ++i) weights[in[i]] = values[i];
        }
    }

    void add(int v, T x) {
        int l = in[v];
        if (parent.empty()) return bit.add(l, x);
        weights[l] += x;
        bit.add_difference(l, out[v], x);
    }

    T query(int u, int v) const {
        int a = in[u], b = in[v];
        if (parent.empty()) {
            if (a > b) swap(a, b);
            return bit.sum(a, b + 1);
        }
        if (a == b) return weights[a];
        if (parent[a] == parent[b]) return weights[a] + weights[parent[a]] + weights[b];
        int w = ancestor.lca(a, b);
        return bit.sum(w + 1, a + 1) + bit.sum(w + 1, b + 1) + weights[w];
    }
};

#endif

/**
 * @brief 木の頂点加算・パス和
 */
