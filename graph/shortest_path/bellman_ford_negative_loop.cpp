#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_NEGATIVE_LOOP_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BELLMAN_FORD_NEGATIVE_LOOP_CPP

#include "../basic/edge.cpp"

template <typename T>
vector<T> bellman_ford_negative_loop(int s, int n, const vector<edge<T>> &edges) {
    vector<T> dist(n, INF<T>);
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
        if (!updated) return dist;
    }

    vector<char> negative(n);
    vector<int> q;
    for (const auto &e : edges) {
        if (!reached[e.from] || negative[e.to]) continue;
        if (dist[e.to] > dist[e.from] + e.cost) {
            negative[e.to] = true;
            q.push_back(e.to);
        }
    }
    if (q.empty()) return dist;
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
    return dist;
}

#endif

/**
 * @brief Bellman-Ford法(負閉路伝播)
 */
