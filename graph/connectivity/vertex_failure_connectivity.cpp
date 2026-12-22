#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_VERTEX_FAILURE_CONNECTIVITY_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_VERTEX_FAILURE_CONNECTIVITY_CPP

#include "../internal/lowlink_dfs.cpp"
#include "../../datastructure/static_range/static_range_minimum.cpp"

class VertexFailureConnectivity : private graph_detail::LowLinkDFS {
    static constexpr int many_children = -2;
    struct Node {
        int size, separated_size, largest, other;
    };
    vector<Node> nodes;
    vector<int> component, by_rank;
    vector<char> cut;
    StaticRangeMinimum<int> finish_rank;
    bool built = false, single_component = false;

    bool inside(int v, int u) const {
        return unsigned(ord[u]) - unsigned(ord[v]) < unsigned(nodes[v].size);
    }

    int side(int u, int x) const {
        if (!inside(x, u)) return -1;
        int a = nodes[x].largest, b = nodes[x].other;
        if (inside(a, u)) return a;
        if (b == many_children) {
            int c = par[u] == x ? u : by_rank[finish_rank.query(ord[x] + 1, ord[u] + 1)];
            return low[c] >= ord[x] ? c : -1;
        }
        return b >= 0 && inside(b, u) ? b : -1;
    }

    bool same_side(int u, int v, int x) const {
        if (u == v) return true;
        if (nodes[x].other == -1) {
            int c = nodes[x].largest;
            return inside(c, u) == inside(c, v);
        }
        int c = side(u, x);
        return c < 0 ? side(v, x) < 0 : inside(c, v);
    }

public:
    explicit VertexFailureConnectivity(int n) : LowLinkDFS(n), nodes(n), component(n), cut(n) {}

    explicit VertexFailureConnectivity(const vector<vector<int>> &adj) : VertexFailureConnectivity(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    bool is_cut_vertex(int v) const {
        assert(built && 0 <= v && v < n);
        return cut[v];
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u != v) {
            built = false;
            edges.emplace_back(u, v);
        }
    }

    void build() {
        assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
        by_rank.resize(n);
        vector<int> rank(n);
        int pos = n;
        bool multiple = false;
        traverse(Graph(n, edges), [&](int v, int p) {
            component[v] = p < 0 ? v : component[p];
            nodes[v] = {1, 0, -1, -1};
            cut[v] = false;
        }, [&](int p, int v) {
            rank[ord[v]] = --pos;
            by_rank[pos] = v;
            auto &parent = nodes[p];
            parent.size += nodes[v].size;
            if (low[v] < ord[p]) return;
            cut[p] = parent.separated_size > 0 || par[p] >= 0;
            int child = v;
            if (parent.largest < 0 || nodes[parent.largest].size < nodes[v].size) swap(parent.largest, child);
            if (parent.other == -1) parent.other = child;
            else {
                parent.other = many_children;
                multiple = true;
            }
            parent.separated_size += nodes[v].size;
        });
        if (multiple) finish_rank.build(std::move(rank));
        single_component = n == 0 || nodes[0].size == n;
        built = true;
    }

    bool connected_without_vertex(int u, int v, int x) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n && 0 <= x && x < n);
        if (u == x || v == x) return false;
        if (!cut[x]) return single_component || component[u] == component[v];
        if (!single_component && component[u] != component[v]) return false;
        return same_side(u, v, x);
    }

    int component_size_without_vertex(int u, int x) const {
        assert(built && 0 <= u && u < n && 0 <= x && x < n);
        if (u == x) return 0;
        int total = n;
        if (!single_component) {
            total = nodes[component[u]].size;
            if (component[u] != component[x]) return total;
        }
        if (!cut[x]) return total - 1;
        int c = side(u, x);
        return c < 0 ? total - 1 - nodes[x].separated_size : nodes[c].size;
    }
};

#endif

/**
 * @brief 頂点除去後の連結判定
 */
