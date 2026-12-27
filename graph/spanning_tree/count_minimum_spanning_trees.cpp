#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_MINIMUM_SPANNING_TREES_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_MINIMUM_SPANNING_TREES_CPP

#include "kruskal.cpp"
#include "count_spanning_trees.cpp"

template<class T>
inline mint count_minimum_spanning_trees(int n, vector<KruskalEdge<T>> edges) {
    assert(n >= 1 && edges.size() <= size_t(numeric_limits<int>::max()));
    for ([[maybe_unused]] const auto &e : edges)
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n);
    if (n == 1) return 1;
    if (edges.size() < size_t(n - 1)) return 0;
    constexpr bool radix = is_integral_v<T> && sizeof(T) <= 8;
    auto less = [](const auto &a, const auto &b) { return a.cost < b.cost; };
    int m = edges.size();
    if constexpr (radix) {
        if (m >= 1024) {
            vector<KruskalEdge<T>> tmp;
            kruskal_detail::stable_sort_by(edges, tmp, [](const auto &e) { return e.cost; });
        } else sort(edges.begin(), edges.end(), less);
    } else sort(edges.begin(), edges.end(), less);

    struct Block {
        int root, first = -1, vertices = 0, count = 0;
    };
    struct Vertex {
        int number, next, first = 0, slot = -1;
    };
    vector<Vertex> adj;
    vector<Block> blocks;
    vector<int> id, local;
    vector<SpanningTreeEdge> part;
    UnionFind uf(n);
    mint answer = 1;
    for (int l = 0, r; l < m && uf.count() > 1; l = r) {
        r = l + 1;
        while (r < m && edges[r].cost == edges[l].cost) ++r;
        if (l + 1 == r) {
            uf.unite(edges[l].from, edges[l].to);
            continue;
        }
        int end = l;
        for (int i = l; i < r; ++i) {
            int u = uf.root(edges[i].from), v = uf.root(edges[i].to);
            if (u == v) continue;
            edges[end].from = u;
            edges[end++].to = v;
        }
        bool cyclic = false;
        for (int i = l; i < end; ++i)
            if (!uf.unite(edges[i].from, edges[i].to)) cyclic = true;
        if (!cyclic) continue;
        if (end - l == 2) {
            answer += answer;
            if (!answer.val) return 0;
            continue;
        }

        if (id.empty()) {
            id.assign(n, -1);
            local.assign(n, -1);
        }
        blocks.clear();
        adj.clear();
        for (int i = l; i < end; ++i) {
            auto &e = edges[i];
            int root = uf.root(e.from);
            if (id[root] < 0) {
                id[root] = blocks.size();
                blocks.push_back({root});
            }
            Block &b = blocks[id[root]];
            auto add = [&](int v) {
                if (local[v] >= 0) return;
                local[v] = adj.size();
                adj.push_back({b.vertices++, b.first});
                b.first = local[v];
            };
            if (e.from > e.to) swap(e.from, e.to);
            add(e.from);
            add(e.to);
            ++adj[local[e.from]].first;
            ++b.count;
        }
        int pos = l;
        for (auto &v : adj) {
            pos += v.first;
            v.first = pos;
        }
        for (int i = l; i < end; ++i) {
            auto &e = edges[i];
            edges[--adj[local[e.from]].first].idx = local[e.to];
        }
        for (const Block &b : blocks) {
            id[b.root] = -1;
            if (b.count == b.vertices - 1) continue;
            if (b.vertices == 2) {
                answer *= b.count;
            } else {
                part.clear();
                for (int t = b.first; t >= 0; t = adj[t].next) {
                    int u = adj[t].number;
                    int last = t + 1 < int(adj.size()) ? adj[t + 1].first : end;
                    for (int i = adj[t].first; i < last; ++i) {
                        Vertex &v = adj[edges[i].idx];
                        if (v.slot < 0 || part[v.slot].u != u) {
                            v.slot = part.size();
                            part.push_back({u, v.number});
                        } else part[v.slot].weight += 1;
                    }
                }
                if (int(part.size()) == b.vertices - 1) {
                    for (const auto &e : part) answer *= e.weight;
                } else answer *= count_spanning_trees(b.vertices, part);
            }
            if (!answer.val) return 0;
        }
        for (int i = l; i < end; ++i) local[edges[i].from] = local[edges[i].to] = -1;
    }
    return uf.count() == 1 ? answer : mint(0);
}

#endif

/**
 * @brief 無向グラフの最小全域木数
 */
