#ifndef FIRIEXP_LIBRARY_GRAPH_DYNAMIC_OFFLINEDYNAMICCONNECTIVITY_CPP
#define FIRIEXP_LIBRARY_GRAPH_DYNAMIC_OFFLINEDYNAMICCONNECTIVITY_CPP

#include "../../datastructure/unionfind/undoableunionfind.cpp"

#include "../internal/edge_timeline.cpp"

struct OfflineDynamicConnectivity : graph_detail::EdgeTimeline {
    int n;
    UndoableUnionFind uf;

    explicit OfflineDynamicConnectivity(int n, int q) : EdgeTimeline(q), n(n), uf(n) {}

    void insert(int t, int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        EdgeTimeline::insert(t, u, v);
    }

    void erase(int t, int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        EdgeTimeline::erase(t, u, v);
    }

    void build() {
        EdgeTimeline::build(true);
    }

    template <class F>
    void run(const F &f) {
        dfs(
            [&](int, const EdgeRange &edges) {
                for (auto &&[u, v] : edges) uf.unite(u, v);
            },
            [&](int, const EdgeRange &edges) {
                if (edges.size()) uf.rollback(uf.get_state() - int(edges.size()));
            },
            [&](int t) {
                if constexpr (is_invocable_v<F, int, UndoableUnionFind &>) {
                    f(t, uf);
                } else {
                    f(t);
                }
            }
        );
    }
};

#endif

/**
 * @brief Offline Dynamic Connectivity
 */
