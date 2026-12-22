#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BICONNECTED_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BICONNECTED_COMPONENTS_CPP

#include "../internal/lowlink_dfs.cpp"

namespace graph_detail {
template<class T>
struct BlockList {
    struct Row {
        typename vector<T>::const_iterator first, last;

        auto begin() const { return first; }
        auto end() const { return last; }
        size_t size() const { return last - first; }
        bool empty() const { return first == last; }
        const T &operator[](size_t i) const {
            assert(i < size());
            return first[i];
        }
    };

    vector<T> data;
    vector<size_t> ends;

    void reset(int n, size_t capacity) {
        data.clear();
        ends.clear();
        data.reserve(capacity);
        ends.reserve(n);
    }

    size_t size() const { return ends.size(); }
    bool empty() const { return ends.empty(); }

    Row operator[](size_t i) const {
        assert(i < size());
        return {data.begin() + (i ? ends[i - 1] : 0), data.begin() + ends[i]};
    }

    void finish() { ends.push_back(data.size()); }
};
}

class BiconnectedComponents : public graph_detail::LowLinkDFS {
    template<bool WithEdges>
    void decompose(const Neighbors &g) {
        struct Entry {
            int vertex, first;
        };
        vector<Entry> vertices;
        vertices.reserve(min(size_t(n), edges.size()));
        vector<pair<int, int>> pending;
        if constexpr (WithEdges) pending.reserve(edges.size());
        traverse(g, [&](int v, int p) {
            if (p < 0) return;
            vertices.push_back({v, int(pending.size()) - 1});
        }, [&](int p, int v) {
            if (low[v] < ord[p]) return;
            bcc_vertices.data.push_back(p);
            Entry entry;
            do {
                entry = vertices.back();
                vertices.pop_back();
                bcc_vertices.data.push_back(entry.vertex);
            } while (entry.vertex != v);
            bcc_vertices.finish();
            if constexpr (WithEdges) {
                while (int(pending.size()) > entry.first) {
                    bcc_edges.data.push_back(pending.back());
                    pending.pop_back();
                }
                bcc_edges.finish();
            }
        }, [&](int u, int v) {
            if constexpr (WithEdges) pending.push_back(minmax(u, v));
        });
    }

public:
    graph_detail::BlockList<pair<int, int>> bcc_edges;
    graph_detail::BlockList<int> bcc_vertices;
    explicit BiconnectedComponents(int n) : LowLinkDFS(n) {}

    explicit BiconnectedComponents(const vector<vector<int>> &adj) : BiconnectedComponents(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    auto component_vertices(int c) const { return bcc_vertices[c]; }

    vector<vector<int>> component_ids() const {
        return graph_detail::block_ids(n, bcc_vertices.size(), bcc_vertices);
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u != v) edges.emplace_back(u, v);
    }

    int build(bool build_edges = true) {
        assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
        bcc_edges.reset(build_edges ? n : 0, build_edges ? edges.size() : 0);
        bcc_vertices.reset(n, n + min(size_t(n), edges.size()));
        Neighbors g;
        if (!edges.empty()) {
            g = Neighbors(n, edges);
            if (build_edges) decompose<true>(g);
            else decompose<false>(g);
        }
        for (int i = 0; i < n; ++i) {
            if (edges.empty()) {
                ord[i] = low[i] = i;
                par[i] = -1;
            } else if (g.start[i] != g.start[i + 1]) continue;
            if (build_edges) bcc_edges.finish();
            bcc_vertices.data.push_back(i);
            bcc_vertices.finish();
        }
        return bcc_vertices.size();
    }
};

/**
 * @brief 二重連結成分分解(Biconnected Components)
 */

#endif
