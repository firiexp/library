#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_MST_SENSITIVITY_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_MST_SENSITIVITY_CPP

#include "kruskal.cpp"
#include "../../util/internal/packed_radix.cpp"

struct MSTSensitivityResult {
    bool exists;
    long long cost;
    vector<optional<long long>> forced, forbidden;
};

inline MSTSensitivityResult mst_sensitivity(int n, const vector<KruskalEdge<long long>> &edges) {
    assert(n >= 1);
    int m = (int)edges.size();
    struct Link { int parent, time; };
    vector<Link> links(n, {-1, n});
    vector<int> tree, other;
    tree.reserve(n - 1);
    other.reserve(m);
    __int128_t cost = 0;
    {
        vector<uint64_t> order(m), tmp;
        long long lo = m ? edges[0].cost : 0, hi = lo;
        for (const auto &e : edges) {
            assert(0 <= e.from && e.from < n);
            assert(0 <= e.to && e.to < n);
            lo = min(lo, e.cost);
            hi = max(hi, e.cost);
        }
        for (int i = 0; i < m; ++i)
            order[i] = ((uint64_t(edges[i].cost) - lo) << 32) | uint32_t(i);
        packed_radix_detail::sort_by_high_word(order, tmp);
        if (uint64_t(hi) - lo > UINT32_MAX) {
            for (auto &key : order) {
                uint32_t id = key;
                uint64_t weight = uint64_t(edges[id].cost) - lo;
                key = (weight & ~uint64_t(UINT32_MAX)) | id;
            }
            packed_radix_detail::sort_by_high_word(order, tmp);
        }
        UnionFind uf(n);
        for (uint64_t key : order) {
            int id = uint32_t(key);
            const auto &e = edges[id];
            auto merged = uf.unite(e.from, e.to);
            if (merged) {
                cost += e.cost;
                tree.push_back(id);
                links[merged.absorbed] = {merged.keep, (int)tree.size()};
            } else other.push_back(id);
        }
    }
    bool exists = (int)tree.size() == n - 1;
    MSTSensitivityResult result{exists, exists ? static_cast<long long>(cost) : 0,
                                vector<optional<long long>>(m), vector<optional<long long>>(m)};
    if (!exists) return result;
    auto opposite = [&](int id, int v) {
        return edges[id].from ^ edges[id].to ^ v;
    };
    vector<int> rank(n), parent_edge(n);
    {
        vector<int> degree(n);
        for (int id : tree) {
            result.forced[id] = result.cost;
            for (int v : {edges[id].from, edges[id].to}) {
                ++degree[v];
                parent_edge[v] ^= id;
            }
        }
        int remaining = n;
        for (int i = 1; i < n; ++i) {
            int v = i;
            while (v && degree[v] == 1) {
                rank[v] = --remaining;
                degree[v] = 0;
                int id = parent_edge[v];
                v = opposite(id, v);
                parent_edge[v] ^= id;
                --degree[v];
            }
        }
    }
    vector<int> jump(n);
    iota(jump.begin(), jump.end(), 0);
    auto top = [&](int v) {
        while (jump[v] != v) v = jump[v] = jump[jump[v]];
        return v;
    };
    for (int id : other) {
        result.forbidden[id] = result.cost;
        const auto &e = edges[id];
        if (e.from == e.to) continue;
        int u = e.from, v = e.to, t = 0;
        while (u != v) {
            if (links[u].time > links[v].time) swap(u, v);
            t = links[u].time;
            u = links[u].parent;
        }
        result.forced[id] = cost + e.cost - edges[tree[t - 1]].cost;
        u = top(e.from);
        v = top(e.to);
        while (u != v) {
            if (rank[u] < rank[v]) swap(u, v);
            int k = parent_edge[u];
            result.forbidden[k] = cost + e.cost - edges[k].cost;
            u = jump[u] = top(opposite(k, u));
        }
    }
    return result;
}

#endif

/**
 * @brief 最小全域木の辺別制約コスト
 */
