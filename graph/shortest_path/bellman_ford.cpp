#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_CPP

#include "../basic/edge.cpp"

namespace bellman_ford_detail {

template <typename T>
using Distance = conditional_t<is_integral_v<T> && sizeof(T) <= 8, __int128, T>;

template <typename T>
vector<T> distances(int s, int n, const vector<edge<T>> &edges, bool mark_negative) {
    vector<Distance<T>> dist(n, INF<T>);
    vector<char> reached(n);
    dist[s] = 0;
    reached[s] = true;
    for (int i = 0; i < n - 1; ++i) {
        bool updated = false;
        for (const auto &e : edges) {
            if (!reached[e.from]) continue;
            auto next = dist[e.from] + e.cost;
            if (!reached[e.to] || dist[e.to] > next) {
                reached[e.to] = true;
                dist[e.to] = next;
                updated = true;
            }
        }
        if (!updated) return {dist.begin(), dist.end()};
    }

    vector<char> negative(mark_negative ? n : 0);
    vector<int> q;
    for (const auto &e : edges) {
        if (!reached[e.from]) continue;
        if (dist[e.to] > dist[e.from] + e.cost) {
            if (!mark_negative) return {};
            if (negative[e.to]) continue;
            negative[e.to] = true;
            q.push_back(e.to);
        }
    }
    if (q.empty()) return {dist.begin(), dist.end()};
    vector<vector<int>> next(n);
    for (const auto &e : edges) next[e.from].push_back(e.to);
    for (size_t i = 0; i < q.size(); ++i) {
        for (int to : next[q[i]]) {
            if (negative[to]) continue;
            negative[to] = true;
            q.push_back(to);
        }
    }
    for (int i = 0; i < n; ++i) {
        if (negative[i]) dist[i] = -INF<T>;
    }
    return {dist.begin(), dist.end()};
}

}

template <typename T>
vector<T> bellman_ford(int s, int n, const vector<edge<T>> &edges) {
    return bellman_ford_detail::distances(s, n, edges, false);
}

template <typename T>
vector<T> bellman_ford_negative_loop(int s, int n, const vector<edge<T>> &edges) {
    return bellman_ford_detail::distances(s, n, edges, true);
}

template <typename T>
vector<int> bellman_ford_negative_cycle(int s, int n, const vector<edge<T>> &edges) {
    vector<bellman_ford_detail::Distance<T>> dist(n);
    vector<unsigned char> reached(n, false);
    vector<int> parent_edge(n, -1);
    reached[s] = true;
    int last = -1;
    for (int step = 0; step < n; ++step) {
        last = -1;
        for (int id = 0; id < (int)edges.size(); ++id) {
            const auto &e = edges[id];
            if (!reached[e.from]) continue;
            auto next = dist[e.from] + e.cost;
            if (reached[e.to] && !(next < dist[e.to])) continue;
            dist[e.to] = next;
            reached[e.to] = true;
            parent_edge[e.to] = id;
            last = e.to;
        }
        if (last == -1) return {};
    }
    for (int i = 0; i < n; ++i) last = edges[parent_edge[last]].from;
    vector<int> cycle;
    int v = last;
    do {
        int id = parent_edge[v];
        cycle.push_back(id);
        v = edges[id].from;
    } while (v != last);
    return {cycle.rbegin(), cycle.rend()};
}

#endif

/**
 * @brief Bellman-Ford法
 */
