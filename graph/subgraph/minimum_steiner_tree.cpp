#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_MINIMUM_STEINER_TREE_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_MINIMUM_STEINER_TREE_CPP

template <class T>
class MinimumSteinerTree {
    struct Edge { int u, v; T cost; };

    int n;
    vector<Edge> edges;
    vector<vector<int>> graph;
    vector<vector<T>> dp;
    vector<vector<int>> trace;

public:
    explicit MinimumSteinerTree(int n) : n(n), graph(n) {
        assert(n > 0);
    }

    int add_edge(int u, int v, T weight) {
        assert(0 <= u && u < n && 0 <= v && v < n && weight >= 0);
        int id = (int)edges.size();
        edges.push_back({u, v, weight});
        graph[u].push_back(id);
        graph[v].push_back(id);
        return id;
    }

    void build(const vector<int> &terminals, bool with_restore = true) {
        if (with_restore) build_impl<true>(terminals);
        else build_impl<false>(terminals);
    }

private:
    template <bool WithRestore>
    void build_impl(const vector<int> &terminals) {
        int k = (int)terminals.size();
        vector<char> pending(n);
        for (int v : terminals) {
            assert(0 <= v && v < n && !pending[v]);
            pending[v] = true;
        }
        int states = 1 << k;
        dp.assign(states, vector<T>(n, INF<T>));
        if constexpr (WithRestore) trace.assign(states, vector<int>(n, -1));
        else vector<vector<int>>().swap(trace);
        for (int i = 0; i < k; ++i) dp[1 << i][terminals[i]] = 0;
        auto later = [](const auto &a, const auto &b) { return a.first > b.first; };
        priority_queue<pair<T, int>, vector<pair<T, int>>, decltype(later)> queue(later);
        const bool sweep = k >= 5;
        vector<int> active;
        for (int mask = 1; mask < states; ++mask) {
            auto &dist = dp[mask];
            for (int sub = (mask - 1) & mask; sub > (mask ^ sub); sub = (sub - 1) & mask) {
                const auto &a = dp[sub];
                const auto &b = dp[mask ^ sub];
                auto merge = [&](int v) {
                    if (INF<T> > numeric_limits<T>::max() / 2 && a[v] >= INF<T> - b[v]) return;
                    T next = a[v] + b[v];
                    if (next >= dist[v]) return;
                    dist[v] = next;
                    if constexpr (WithRestore) trace[mask][v] = sub;
                };
                if (active.empty()) {
                    for (int v = 0; v < n; ++v) merge(v);
                } else {
                    for (int v : active) merge(v);
                }
            }
            T bound = INF<T>;
            auto relax = [&](int v, auto push) {
                T value = dist[v];
                if (value == bound) return;
                for (int id : graph[v]) {
                    const auto &e = edges[id];
                    if (e.cost >= INF<T> - value) continue;
                    int u = e.u ^ e.v ^ v;
                    T next = value + e.cost;
                    if (next >= dist[u]) continue;
                    dist[u] = next;
                    if constexpr (WithRestore) trace[mask][u] = -id - 2;
                    push(u);
                }
            };
            auto enqueue = [&](int u) { queue.emplace(dist[u], u); };
            if ((mask & (mask - 1)) == 0) {
                enqueue(terminals[__builtin_ctz(mask)]);
            } else if (!active.empty()) {
                for (int v : active) if (dist[v] < INF<T>) enqueue(v);
            } else if (!sweep) {
                for (int v = 0; v < n; ++v) if (dist[v] < INF<T>) enqueue(v);
            } else {
                bound = *max_element(dist.begin(), dist.end());
                auto mark = [&](int u) { pending[u] = true; };
                for (int v = 0; v < n; ++v) {
                    pending[v] = false;
                    relax(v, mark);
                }
                for (int v = n - 1; v >= 0; --v) {
                    if (!pending[v]) continue;
                    pending[v] = false;
                    relax(v, mark);
                }
                for (int v = 0; v < n; ++v) if (pending[v]) enqueue(v);
            }
            while (!queue.empty()) {
                auto [value, v] = queue.top();
                queue.pop();
                if (value == dist[v]) relax(v, enqueue);
            }
            for (int t : terminals) if (dist[t] == INF<T>) return;
            if (mask > 2 || !sweep || !active.empty()) continue;
            if (find(dist.begin(), dist.end(), INF<T>) != dist.end()) {
                for (int v = 0; v < n; ++v) if (dist[v] < INF<T>) active.push_back(v);
            } else {
                for (int v = 0; v < n; ++v) {
                    auto &ids = graph[v];
                    ids.erase(remove_if(ids.begin(), ids.end(), [&](int id) {
                        const auto &e = edges[id];
                        return e.cost > dist[v] && e.cost - dist[v] > dist[e.u ^ e.v ^ v];
                    }), ids.end());
                }
            }
        }
    }

public:
    T cost(int v) const {
        return dp.back()[v];
    }

    vector<int> restore(int v) const {
        assert(!trace.empty());
        if (cost(v) == INF<T>) return {};
        vector<int> result, parent(n, -1);
        auto root = [&](auto &&self, int u) -> int {
            return parent[u] < 0 ? u : parent[u] = self(self, parent[u]);
        };
        vector<pair<int, int>> pending{ { (int)dp.size() - 1, v } };
        while (!pending.empty()) {
            auto [mask, u] = pending.back();
            pending.pop_back();
            int step = trace[mask][u];
            if (step == -1) continue;
            if (step >= 0) {
                pending.emplace_back(step, u);
                pending.emplace_back(mask ^ step, u);
            } else {
                int id = -step - 2;
                const auto &e = edges[id];
                pending.emplace_back(mask, e.u ^ e.v ^ u);
                int a = root(root, e.u), b = root(root, e.v);
                if (a == b) continue;
                if (parent[a] > parent[b]) swap(a, b);
                parent[a] += parent[b];
                parent[b] = a;
                result.push_back(id);
            }
        }
        return result;
    }
};

#endif

/**
 * @brief 最小シュタイナー木
 */
