#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_CPP

#include "../basic/edge.cpp"

namespace dijkstra_detail {

template<class T>
using Heap = priority_queue<pair<T, int>, vector<pair<T, int>>, greater<>>;

template<class T, class Queue, class Visit>
void run(vector<T> &dist, Queue &q, Visit visit) {
    while (!q.empty()) {
        auto current = q.top();
        q.pop();
        int v = current.second;
        if (dist[v] < current.first) continue;
        visit(v, [&](int to, const T &weight) {
            T next = current.first + weight;
            if (dist[to] <= next) return false;
            dist[to] = next;
            q.emplace(next, to);
            return true;
        });
    }
}

template<class T>
auto neighbors(const vector<vector<edge<T>>> &g) {
    return [&g](int v, auto relax) {
        for (const auto &e : g[v]) relax(e.to, e.cost);
    };
}

template<class T, class Queue, class Visit>
vector<T> from_source(int s, int n, Visit visit) {
    vector<T> dist(n, INF<T>);
    dist[s] = T(0);
    Queue q;
    q.emplace(T(0), s);
    run(dist, q, visit);
    return dist;
}

}

template<class T>
vector<T> dijkstra(int s, const vector<vector<edge<T>>> &g) {
    return dijkstra_detail::from_source<T, dijkstra_detail::Heap<T>>(
        s, g.size(), dijkstra_detail::neighbors(g));
}

template<class T>
vector<T> dijkstra_from_distances(vector<T> initial, const vector<vector<edge<T>>> &g) {
    dijkstra_detail::Heap<T> q;
    for (int v = 0; v < (int)initial.size(); ++v) {
        if (initial[v] != INF<T>) q.emplace(initial[v], v);
    }
    dijkstra_detail::run(initial, q, dijkstra_detail::neighbors(g));
    return initial;
}

template<class T>
struct DijkstraResult {
    vector<T> dist;
    vector<int> parent;

    vector<int> path_to(int t) const {
        if (t < 0 || t >= (int)dist.size() || dist[t] == INF<T>) return {};
        vector<int> path;
        for (; t != -1; t = parent[t]) path.push_back(t);
        reverse(path.begin(), path.end());
        return path;
    }
};

template<class T>
struct DijkstraEdgeResult : DijkstraResult<T> {
    vector<int> parent_edge;

    vector<int> edge_path_to(int t) const {
        if (t < 0 || t >= (int)parent_edge.size()) return {};
        vector<int> path;
        for (; parent_edge[t] != -1; t = this->parent[t]) path.push_back(parent_edge[t]);
        reverse(path.begin(), path.end());
        return path;
    }
};

template<class T>
DijkstraResult<T> dijkstra_restore(int s, const vector<vector<edge<T>>> &g) {
    vector<int> parent(g.size(), -1);
    auto visit = [&](int v, auto relax) {
        for (const auto &e : g[v]) {
            if (relax(e.to, e.cost)) parent[e.to] = v;
        }
    };
    auto dist = dijkstra_detail::from_source<T, dijkstra_detail::Heap<T>>(s, g.size(), visit);
    return {std::move(dist), std::move(parent)};
}

template<class T>
DijkstraEdgeResult<T> dijkstra_restore(int s, int n, const vector<edge<T>> &edges) {
    vector<int> start(n + 1);
    for (const auto &e : edges) ++start[e.from];
    for (int v = 0; v < n; ++v) start[v + 1] += start[v];
    vector<int> adjacent(edges.size());
    for (int id = (int)edges.size(); id > 0;) {
        --id;
        adjacent[--start[edges[id].from]] = id;
    }
    vector<int> parent(n, -1), parent_edge(n, -1);
    auto visit = [&](int v, auto relax) {
        for (int i = start[v]; i < start[v + 1]; ++i) {
            int id = adjacent[i];
            const auto &e = edges[id];
            if (relax(e.to, e.cost)) {
                parent[e.to] = v;
                parent_edge[e.to] = id;
            }
        }
    };
    auto dist = dijkstra_detail::from_source<T, dijkstra_detail::Heap<T>>(s, n, visit);
    return {{std::move(dist), std::move(parent)}, std::move(parent_edge)};
}

#endif

/**
 * @brief Dijkstra法
 */
