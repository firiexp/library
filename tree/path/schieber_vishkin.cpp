#ifndef FIRIEXP_LIBRARY_TREE_PATH_SCHIEBER_VISHKIN_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_SCHIEBER_VISHKIN_CPP

#include "../../graph/internal/csr.cpp"

class SchieberVishkinLCA {
    struct Node {
        unsigned label, mask;
    };
    vector<Node> nodes;
    vector<int> above, rank;

    static unsigned high(unsigned x) { return 1u << (31 - __builtin_clz(x)); }
    static unsigned low(unsigned x) { return x & -x; }

    int enter(int v, unsigned bit) const {
        auto [label, mask] = nodes[v];
        unsigned below = mask & (bit - 1);
        if (!below) return v;
        unsigned child = high(below);
        return above[(label & -child) | child];
    }

    int earlier(int u, int v) const {
        if (rank.empty()) return min(u, v);
        return rank[u] < rank[v] ? u : v;
    }

    template<class Vertex>
    void build(const vector<int>& parent, Vertex vertex) {
        int n = parent.size();
        vector<unsigned> offset(n, 1);
        for (int i = n - 1; i > 0; --i) {
            int v = vertex(i);
            offset[parent[v]] += offset[v];
        }
        int root = vertex(0);
        nodes[root] = {high(n), high(n)};
        offset[root] = 1;
        for (int i = 1; i < n; ++i) {
            int v = vertex(i);
            int p = parent[v];
            unsigned left = offset[p], right = left + offset[v];
            offset[p] = right;
            offset[v] = left + 1;
            unsigned bit = high(left ^ right);
            unsigned label = right & -bit;
            nodes[v] = {label, nodes[p].mask | bit};
            if (label != nodes[p].label) above[label] = p;
        }
    }

    void build_edges(int n, const vector<pair<int, int>>& edges, int root) {
        assert(0 <= root && root < n && (int)edges.size() == n - 1);
        graph_detail::CSR<graph_detail::CSRKind::undirected_edge_ids> g(n, edges);
        vector<int> parent(n, -1), order;
        order.reserve(n);
        order.push_back(root);
        rank.resize(n);
        for (int i = 0; i < (int)order.size(); ++i) {
            int v = order[i];
            rank[v] = i;
            for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
                auto [a, b] = edges[g.elist[j]];
                int u = a == v ? b : a;
                if (u == parent[v]) continue;
                assert(u != root && parent[u] == -1);
                parent[u] = v;
                order.push_back(u);
            }
        }
        assert((int)order.size() == n);
        build(parent, [&](int i) { return order[i]; });
    }

public:
    explicit SchieberVishkinLCA(const vector<int>& parent)
        : nodes(parent.size()), above(parent.size() + 1) {
        int n = parent.size();
        if (!n) return;
        bool ordered = parent[0] == -1;
        for (int v = 1; v < n; ++v) ordered &= (unsigned)parent[v] < (unsigned)v;
        if (ordered) {
            build(parent, [](int i) { return i; });
            return;
        }
        vector<pair<int, int>> edges;
        edges.reserve(n - 1);
        int root = -1;
        for (int v = 0; v < n; ++v) {
            if (parent[v] == -1) root = v;
            else {
                assert(0 <= parent[v] && parent[v] < n);
                edges.emplace_back(parent[v], v);
            }
        }
        build_edges(n, edges, root);
    }

    SchieberVishkinLCA(int n, const vector<pair<int, int>>& edges, int root = 0)
        : nodes(n), above(n + 1) {
        if (n) build_edges(n, edges, root);
    }

    int lca(int u, int v) const {
        assert(0 <= u && u < (int)nodes.size() && 0 <= v && v < (int)nodes.size());
        if (u == v) return u;
        auto a = nodes[u], b = nodes[v];
        if (a.label == b.label) return earlier(u, v);
        unsigned split = high(a.label ^ b.label);
        unsigned bit = low(a.mask & b.mask & -split);
        return earlier(enter(u, bit), enter(v, bit));
    }
};

#endif

/**
 * @brief 最近共通祖先(Schieber-Vishkin法)
 */
