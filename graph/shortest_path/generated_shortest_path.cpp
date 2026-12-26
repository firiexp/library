#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_GENERATED_SHORTEST_PATH_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_GENERATED_SHORTEST_PATH_CPP

template<class T>
struct ShortestPaths {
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
struct ShortestPath {
    T dist;
    vector<int> path;
};

namespace gen_sp_detail {
    template<class T, class S, class Push>
    inline ShortestPaths<T> init(int n, const S &src, Push push) {
        assert(n >= 0);
        ShortestPaths<T> res{vector<T>(n, INF<T>), vector<int>(n, -1)};
        auto add = [&](int s) {
            assert(0 <= s && s < n);
            if (res.dist[s] == T(0)) return;
            push(s, res.dist);
            res.dist[s] = T(0);
        };
        if constexpr (is_integral_v<S>) add(src);
        else for (int s : src) add(s);
        return res;
    }

    template<bool To, class T>
    inline auto finish(ShortestPaths<T> res, int t) {
        if constexpr (To) return ShortestPath<T>{res.dist[t], res.path_to(t)};
        else return res;
    }

    template<class T>
    struct RadixQueue {
        static constexpr int bits = 4, radix = 1 << bits;
        static constexpr int buckets = radix * ((numeric_limits<T>::digits + bits - 1) / bits);

        array<vector<int>, buckets> q;
        array<T, buckets> low;
        T last = 0;
        array<unsigned, buckets / radix> active{};
        unsigned levels = 0;

        static int lowest(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
            return __builtin_ctz(x);
#else
            int n = 0;
            while (!(x & 1)) {
                ++n;
                x >>= 1;
            }
            return n;
#endif
        }

        int index(T d) const {
            assert(last <= d);
            if (d == last) return 0;
            auto diff = (unsigned long long)(d ^ last);
#if defined(__GNUC__) || defined(__clang__)
            int k = (numeric_limits<unsigned long long>::digits - 1 - __builtin_clzll(diff)) / bits;
#else
            int k = 0;
            while (diff >>= bits) ++k;
#endif
            return k * radix + ((d >> (k * bits)) & (radix - 1));
        }

        void push(int v, T d, T old = INF<T>) {
            int i = index(d);
            auto &b = q[i];
            if (b.empty()) {
                active[i / radix] |= 1u << (i % radix);
                levels |= 1u << (i / radix);
                low[i] = d;
            } else {
                if (d < low[i]) low[i] = d;
                if (old != INF<T> && index(old) == i) return;
            }
            b.push_back(v);
        }

        int pop(const vector<T> &dist) {
            while (levels) {
                int k = lowest(levels), j = lowest(active[k]);
                int i = k * radix + j;
                auto &b = q[i];
                last = low[i];
                int v = -1;
                if (k == 0 || b.size() == 1) {
                    v = b.back();
                    b.pop_back();
                } else {
                    for (int u : b) if (dist[u] >= last) push(u, dist[u]);
                    b.clear();
                }
                if (b.empty()) {
                    active[k] ^= 1u << j;
                    if (!active[k]) levels ^= 1u << k;
                }
                if (v >= 0 && dist[v] == last) return v;
            }
            return -1;
        }
    };

    template<class T, bool Integral = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8>
    struct Queue {
        using Entry = pair<T, int>;
        vector<Entry> heap;
        struct Later {
            bool operator()(const Entry &a, const Entry &b) const { return a.first > b.first; }
        };

        void push(int v, T d, const vector<T> &) {
            heap.emplace_back(d, v);
            push_heap(heap.begin(), heap.end(), Later{});
        }

        int pop(const vector<T> &dist) {
            while (!heap.empty()) {
                pop_heap(heap.begin(), heap.end(), Later{});
                auto [d, v] = heap.back();
                heap.pop_back();
                if (dist[v] == d) return v;
            }
            return -1;
        }
    };

    template<class T>
    struct Queue<T, true> {
        using Entry = pair<T, int>;
        vector<Entry> heap;
        unique_ptr<RadixQueue<T>> radix;
        struct Later {
            bool operator()(const Entry &a, const Entry &b) const { return a.first > b.first; }
        };

        void push(int v, T d, const vector<T> &dist) {
            if (!radix && heap.size() >= 64) {
                radix = make_unique<RadixQueue<T>>();
                for (auto [w, u] : heap) {
                    if (dist[u] == w) radix->push(u, w);
                }
                heap.clear();
            }
            if (radix) {
                radix->push(v, d, dist[v]);
                return;
            }
            heap.emplace_back(d, v);
            push_heap(heap.begin(), heap.end(), Later{});
        }

        int pop(const vector<T> &dist) {
            if (radix) return radix->pop(dist);
            while (!heap.empty()) {
                pop_heap(heap.begin(), heap.end(), Later{});
                auto [d, v] = heap.back();
                heap.pop_back();
                if (dist[v] == d) return v;
            }
            return -1;
        }
    };

    template<bool To, class T, class S, class F>
    inline auto dijkstra(int n, const S &src, int t, F adj) {
        if constexpr (To) assert(0 <= t && t < n);
        Queue<T> q;
        auto res = init<T>(n, src, [&](int s, const auto &dist) { q.push(s, T(0), dist); });
        while (true) {
            int v = q.pop(res.dist);
            if (v < 0) break;
            T d = res.dist[v];
            if constexpr (To) if (d >= res.dist[t]) break;
            adj(v, [&](int to, T cost) {
                assert(0 <= to && to < n && cost >= T(0));
                if (cost >= INF<T> - d) return;
                T nd = d + cost;
                if (res.dist[to] <= nd) return;
                q.push(to, nd, res.dist);
                res.dist[to] = nd;
                res.parent[to] = v;
            });
        }
        return finish<To>(std::move(res), t);
    }

    template<bool To, class S, class F>
    inline auto bfs(int n, const S &src, int t, F adj) {
        if constexpr (To) assert(0 <= t && t < n);
        vector<int> q;
        q.reserve(n);
        auto res = init<int>(n, src, [&](int s, const auto &) { q.push_back(s); });
        for (size_t i = 0; i < q.size(); ++i) {
            int v = q[i];
            if constexpr (To) if (v == t) break;
            adj(v, [&](int to) {
                assert(0 <= to && to < n);
                if (res.dist[to] != INF<int>) return;
                res.dist[to] = res.dist[v] + 1;
                res.parent[to] = v;
                q.push_back(to);
            });
        }
        return finish<To>(std::move(res), t);
    }

    template<bool To, class T, class S, class F>
    inline auto bfs01(int n, const S &src, int t, F adj) {
        if constexpr (To) assert(0 <= t && t < n);
        deque<int> q;
        auto res = init<T>(n, src, [&](int s, const auto &) { q.push_back(s); });
        vector<char> done(n);
        while (!q.empty()) {
            int v = q.front();
            q.pop_front();
            if (done[v]) continue;
            done[v] = true;
            if constexpr (To) if (v == t) break;
            adj(v, [&](int to, T cost) {
                assert(0 <= to && to < n && (cost == T(0) || cost == T(1)));
                T nd = res.dist[v] + cost;
                if (res.dist[to] <= nd) return;
                res.dist[to] = nd;
                res.parent[to] = v;
                if (cost == T(0)) q.push_front(to);
                else q.push_back(to);
            });
        }
        return finish<To>(std::move(res), t);
    }
}

template<class T, class S = vector<int>, class F>
inline ShortestPaths<T> dijkstra_generated(int n, const S &src, F adj) {
    return gen_sp_detail::dijkstra<false, T>(n, src, -1, std::move(adj));
}

template<class T, class S = vector<int>, class F>
inline ShortestPath<T> dijkstra_generated_to(int n, const S &src, int t, F adj) {
    return gen_sp_detail::dijkstra<true, T>(n, src, t, std::move(adj));
}

template<class S = vector<int>, class F>
inline ShortestPaths<int> bfs_generated(int n, const S &src, F adj) {
    return gen_sp_detail::bfs<false>(n, src, -1, std::move(adj));
}

template<class S = vector<int>, class F>
inline ShortestPath<int> bfs_generated_to(int n, const S &src, int t, F adj) {
    return gen_sp_detail::bfs<true>(n, src, t, std::move(adj));
}

template<class T = int, class S = vector<int>, class F>
inline ShortestPaths<T> bfs01_generated(int n, const S &src, F adj) {
    return gen_sp_detail::bfs01<false, T>(n, src, -1, std::move(adj));
}

template<class T = int, class S = vector<int>, class F>
inline ShortestPath<T> bfs01_generated_to(int n, const S &src, int t, F adj) {
    return gen_sp_detail::bfs01<true, T>(n, src, t, std::move(adj));
}

#endif

/**
 * @brief 陽に辺を持たないグラフの最短路
 */
