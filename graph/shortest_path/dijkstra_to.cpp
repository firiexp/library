#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_TO_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_TO_CPP

#include "../basic/edge.cpp"
#include "../../datastructure/heap/radixheap.cpp"

template<class T>
pair<T, vector<int>> dijkstra_to(int s, int t, int n, const vector<edge<T>> &edges) {
    static_assert(is_same_v<T, int> || is_same_v<T, long long>);
    using U = make_unsigned_t<T>;
    assert(0 <= s && s < n && 0 <= t && t < n);
    if (s == t) return {T(0), {}};
    vector<int> start(n + 1), adjacent(edges.size());
    for (const auto &e : edges) {
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n && e.cost >= 0);
        ++start[e.from];
    }
    if (start[s] == 0) return {INF<T>, {}};
    for (int i = 0; i < n; ++i) start[i + 1] += start[i];
    for (int id = (int)edges.size() - 1; id >= 0; --id) adjacent[--start[edges[id].from]] = id;

    vector<T> dist(n, INF<T>);
    vector<pair<int, int>> prev(n);
    dist[s] = 0;
    auto later = [](const auto &a, const auto &b) { return a.first > b.first; };
    using Heap = priority_queue<pair<T, int>, vector<pair<T, int>>, decltype(later)>;
    Heap heap(later);
    heap.emplace(T(0), s);
    auto run = [&](auto &q) {
        while (!q.empty()) {
            auto [d, v] = q.top();
            if (d >= dist[t]) break;
            if constexpr (is_same_v<decay_t<decltype(q)>, Heap>) {
                if (q.size() + (start[v + 1] - start[v]) > 128) return true;
            }
            q.pop();
            if (d != dist[v]) continue;
            for (int i = start[v]; i < start[v + 1]; ++i) {
                int id = adjacent[i];
                const auto &e = edges[id];
                U value = U(d) + U(e.cost);
                if (value >= U(dist[e.to])) continue;
                T nd = T(value);
                dist[e.to] = nd;
                prev[e.to] = {v, id};
                q.emplace(nd, e.to);
            }
        }
        return false;
    };
    if (run(heap)) {
        RadixHeap<T, int> q;
        while (!heap.empty()) {
            auto [d, u] = heap.top();
            heap.pop();
            q.emplace(d, u);
        }
        run(q);
    }
    if (dist[t] == INF<T>) return {INF<T>, {}};
    int first = n;
    for (int x = t; x != s; x = prev[x].first) start[--first] = prev[x].second;
    return {dist[t], vector<int>(start.begin() + first, start.begin() + n)};
}

#endif

/**
 * @brief 2頂点間の最短路復元(Dijkstra法)
 */
