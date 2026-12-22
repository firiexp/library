#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_CPP

#include "../basic/edge.cpp"

namespace dijkstra_detail {

template<class T>
class Heap {
    using Entry = pair<T, int>;
    vector<Entry> heap;

    void sink(size_t i, Entry x) {
        size_t n = heap.size();
        while (4 * i + 1 < n) {
            size_t j = 4 * i + 1;
            if (n - j >= 4) {
                size_t a = j + (heap[j + 1].first < heap[j].first);
                size_t b = j + 2 + (heap[j + 3].first < heap[j + 2].first);
                j = heap[b].first < heap[a].first ? b : a;
            } else {
                for (size_t k = j + 1; k < n; ++k) {
                    if (heap[k].first < heap[j].first) j = k;
                }
            }
            if (!(heap[j].first < x.first)) break;
            heap[i] = heap[j];
            i = j;
        }
        heap[i] = x;
    }

    void build() {
        for (size_t i = (heap.size() + 2) / 4; i; --i) sink(i - 1, heap[i - 1]);
    }

public:
    Heap() = default;
    explicit Heap(const vector<T> &dist) {
        heap.reserve(dist.size());
        for (int v = 0; v < (int)dist.size(); ++v) {
            if (dist[v] != INF<T>) heap.emplace_back(dist[v], v);
        }
        build();
    }

    void compact(const vector<T> &dist) {
        auto stale = [&](const Entry &x) { return dist[x.second] < x.first; };
        heap.erase(remove_if(heap.begin(), heap.end(), stale), heap.end());
        build();
    }

    size_t size() const { return heap.size(); }
    void reserve(size_t n) { heap.reserve(n); }
    Entry top() const { return heap[0]; }

    void emplace(T d, int v) {
        size_t i = heap.size();
        heap.emplace_back(d, v);
        while (i) {
            size_t p = (i - 1) / 4;
            if (!(d < heap[p].first)) break;
            heap[i] = heap[p];
            i = p;
        }
        heap[i] = {d, v};
    }

    void pop() {
        auto x = heap.back();
        heap.pop_back();
        if (!heap.empty()) sink(0, x);
    }
};

template<class T, class Queue, class Visit>
void run(vector<T> &dist, Queue &q, Visit visit) {
    size_t active = q.size();
    while (active) {
        auto current = q.top();
        q.pop();
        int v = current.second;
        if (dist[v] < current.first) continue;
        --active;
        visit(v, [&](int to, const T &weight) {
            assert(weight >= T(0));
            if constexpr (is_integral_v<T>) {
                if (current.first > numeric_limits<T>::max() - weight) return false;
            }
            T next = current.first + weight;
            if (dist[to] <= next) return false;
            active += dist[to] == INF<T>;
            dist[to] = next;
            q.emplace(next, to);
            if constexpr (is_same_v<Queue, Heap<T>>) {
                if (q.size() >= 2 * active) q.compact(dist);
            }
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
    assert(0 <= s && s < n);
    vector<T> dist(n, INF<T>);
    dist[s] = T(0);
    Queue q;
    if constexpr (is_same_v<Queue, Heap<T>>) q.reserve(n);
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
    assert(initial.size() == g.size());
    dijkstra_detail::Heap<T> q(initial);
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

template<class T, class Queue = dijkstra_detail::Heap<T>>
DijkstraEdgeResult<T> dijkstra_restore(int s, int n, const vector<edge<T>> &edges) {
    assert(0 <= s && s < n);
    assert(edges.size() <= size_t(numeric_limits<int>::max()));
    vector<int> start(size_t(n) + 1);
    for (const auto &e : edges) {
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n && e.cost >= T(0));
        ++start[e.from];
    }
    if constexpr (!is_same_v<Queue, dijkstra_detail::Heap<T>>) {
        if (!start[s]) {
            vector<T> dist(n, INF<T>);
            dist[s] = T(0);
            return {{std::move(dist), vector<int>(n, -1)}, vector<int>(n, -1)};
        }
    }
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
    auto dist = dijkstra_detail::from_source<T, Queue>(s, n, visit);
    return {{std::move(dist), std::move(parent)}, std::move(parent_edge)};
}

#endif

/**
 * @brief Dijkstra法
 */
