#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_CPP

#include "../basic/edge.cpp"

namespace bellman_ford_detail {

template <typename T>
using Distance = conditional_t<is_integral_v<T> && sizeof(T) <= 8, __int128, T>;

template <typename T>
vector<T> distances(int s, int n, const vector<edge<T>> &edges, bool mark_negative) {
    vector<Distance<T>> dist(n, INF<T>);
    vector<unsigned char> changed(n);
    dist[s] = 0;
    changed[s] = 1;
    int round = 1;
    for (int i = 0; i < n; ++i) {
        if (i >= 12 && round < 254) ++round;
        bool updated = false;
        for (const auto &e : edges) {
            if (changed[e.from] < round) continue;
            auto next = dist[e.from] + e.cost;
            if (!changed[e.to] || dist[e.to] > next) {
                changed[e.to] = round + 1;
                dist[e.to] = next;
                updated = true;
            }
        }
        if (!updated) return {dist.begin(), dist.end()};
        if (i + 1 == n && !mark_negative) return {};
        if (i >= 47 && (i + 1LL) * edges.size() >= 24ULL * n) break;
    }

    vector<int> head(n, -1), link(edges.size());
    for (int i = (int)edges.size() - 1; i >= 0; --i) {
        int u = edges[i].from;
        link[i] = head[u];
        head[u] = i;
    }

    vector<int> active, next, length(n), ancestor(n);
    vector<char> queued(n);
    for (int u = 0; u < n; ++u) if (changed[u] > round) active.push_back(u);
    while (!active.empty()) {
        next.clear();
        for (int u : active) {
            for (int i = head[u]; i >= 0; i = link[i]) {
                const auto &e = edges[i];
                int v = e.to;
                if (length[v] == n) continue;
                if (length[u] == n) {
                    length[v] = n;
                } else {
                    auto value = dist[u] + e.cost;
                    if (changed[v] && !(dist[v] > value)) continue;
                    dist[v] = value;
                    changed[v] = 1;
                    int len = length[u] + 1;
                    ancestor[v] = (len & (len - 1)) ? ancestor[u] : u;
                    length[v] = ancestor[v] == v ? n : len;
                }
                if (length[v] == n) {
                    if (!mark_negative) return {};
                    dist[v] = -INF<T>;
                }
                if (!queued[v]) {
                    next.push_back(v);
                    queued[v] = true;
                }
            }
        }
        active.swap(next);
        for (int v : active) queued[v] = false;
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
