#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_TO_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_TO_CPP

#include "../basic/edge.cpp"
#include "../../datastructure/heap/radixheap.cpp"

template<class T>
inline pair<T, vector<int>> dijkstra_to(int s, int t, int n, const vector<edge<T>> &edges) {
    static_assert(is_same_v<T, int> || is_same_v<T, long long>);
    using U = make_unsigned_t<T>;
    assert(0 <= s && s < n && 0 <= t && t < n);
    if (s == t) return {T(0), {}};
    assert(edges.size() <= size_t(numeric_limits<int>::max()));
    vector<int> head(size_t(n) + 1);
    bool reaches = false;
    for (const auto &e : edges) {
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n && e.cost >= 0);
        ++head[e.from];
        reaches |= e.to == t;
    }
    if (!head[s] || !reaches) return {INF<T>, {}};
    vector<T> dist(n);
    int offset = 0;
    for (int i = 0; i < n; ++i) {
        dist[i] = head[i] ? INF<T> : 0;
        offset += head[i];
        head[i] = offset;
    }
    head[n] = offset;
    vector<int> adj(edges.size());
    for (int id = (int)edges.size() - 1; id >= 0; --id) adj[--head[edges[id].from]] = id;

    constexpr int limit = 64;
    struct State { int id, parent; };
    vector<State> trace;
    trace.reserve(min(edges.size(), 2 * size_t(n)));
    vector<int> path;
    vector<int> back;
    State answer{-1, 0};
    using Entry = pair<T, State>;
    auto greater_cost = [](const Entry &a, const Entry &b) { return a.first > b.first; };
    using Heap = priority_queue<Entry, vector<Entry>, decltype(greater_cost)>;
    Heap heap(greater_cost);
    heap.emplace(0, State{s, 0});
    dist[s] = 0;
    dist[t] = INF<T>;
    T best = INF<T>;
    auto run = [&](auto &q) {
        while (!q.empty()) {
            constexpr bool small = is_same_v<decay_t<decltype(q)>, Heap>;
            auto [d, item] = q.top();
            if (d >= best) break;
            int v = item.id;
            int j = head[v], end = head[v + 1];
            if constexpr (small) {
                if (q.size() + (end - j) > limit) return true;
            }
            q.pop();
            if (d != dist[v]) continue;
            int last = item.parent;
            if constexpr (!small) back[v] = last;
            while (j < end) {
                int id = adj[j++];
                const auto &e = edges[id];
                U nd = U(d) + U(e.cost);
                if (nd >= U(min(best, dist[e.to]))) continue;
                dist[e.to] = T(nd);
                if (e.to == t) {
                    best = T(nd);
                    answer = {id, last};
                } else if constexpr (!small) {
                    q.emplace(T(nd), State{e.to, -1 - id});
                } else if (j == end && q.empty() && head[e.to + 1] - head[e.to] < limit) {
                    if (!last && best == INF<T>) path.push_back(id);
                    else {
                        trace.push_back({id, last});
                        last = trace.size();
                    }
                    d = T(nd);
                    j = head[e.to];
                    end = head[e.to + 1];
                } else {
                    trace.push_back({id, last});
                    q.emplace(T(nd), State{e.to, int(trace.size())});
                }
            }
        }
        return false;
    };
    if (run(heap)) {
        back.resize(n);
        RadixHeap<T, State> q;
        while (!heap.empty()) {
            auto [d, item] = heap.top();
            heap.pop();
            q.emplace(d, item);
        }
        run(q);
    }
    if (best == INF<T>) return {best, {}};
    int first = n - 1;
    head[first] = answer.id;
    int i = answer.parent;
    while (i < 0) {
        int id = -1 - i;
        head[--first] = id;
        i = back[edges[id].from];
    }
    for (; i; i = trace[i - 1].parent) head[--first] = trace[i - 1].id;
    path.insert(path.end(), head.begin() + first, head.begin() + n);
    return {best, std::move(path)};
}

#endif

/**
 * @brief 2頂点間の最短路復元(Dijkstra法)
 */
