#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_FLOYD_WARSHALL_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_FLOYD_WARSHALL_CPP

#include "../basic/edge.cpp"
#include "../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
namespace floyd_warshall_detail {
template<class T>
__attribute__((target("avx2"))) void relax(T *target, const T *row, int n, T base) {
    typedef T Vec __attribute__((vector_size(32)));
    constexpr int width = sizeof(Vec) / sizeof(T);
    int v = 0;
    for (; v <= n - width; v += width) {
        Vec old, cost;
        __builtin_memcpy(&old, target + v, sizeof(Vec));
        __builtin_memcpy(&cost, row + v, sizeof(Vec));
        Vec next = cost + base;
        Vec best = next < old ? next : old;
        __builtin_memcpy(target + v, &best, sizeof(Vec));
    }
    for (; v < n; ++v) target[v] = min(target[v], T(base + row[v]));
}
}
#endif

template <class T>
vector<vector<T>> floyd_warshall(int n, const vector<edge<T>> &edges) {
    static_assert(numeric_limits<T>::is_integer && numeric_limits<T>::is_signed);
    static_assert(0 < INF<T> && INF<T> <= numeric_limits<T>::max() / 2);
    assert(n >= 1);
    vector<vector<T>> dist(n, vector<T>(n, INF<T>));
    for (int v = 0; v < n; ++v) dist[v][v] = 0;
    for (const auto &e : edges) {
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n);
        assert(-INF<T> < e.cost && e.cost < INF<T>);
        if (e.from == e.to && e.cost < 0) return {};
        dist[e.from][e.to] = min(dist[e.from][e.to], e.cost);
    }
    if (edges.empty()) return dist;
    vector<int> columns(n);
#if FIRIEXP_HAS_X86_SIMD
    const bool use_avx2 = is_integral_v<T> && (sizeof(T) == 4 || sizeof(T) == 8) && n >= 32 && FIRIEXP_SIMD_HAS_AVX2();
#endif
    for (int k = 0; k < n; ++k) {
        const auto &row = dist[k];
        if (row[k] < 0) return {};
        int count = 0;
        for (int v = 0; v < n; ++v) {
            columns[count] = v;
            count += row[v] != INF<T>;
        }
        if (count == 1) continue;
        for (int u = 0; u < n; ++u) {
            auto &target = dist[u];
            T base = target[k];
            if (u == k || base == INF<T>) continue;
            if (count == n || (base >= 0 && count >= n / 2)) {
#if FIRIEXP_HAS_X86_SIMD
                if constexpr (is_integral_v<T> && (sizeof(T) == 4 || sizeof(T) == 8)) {
                    if (use_avx2) {
                        floyd_warshall_detail::relax(target.data(), row.data(), n, base);
                        continue;
                    }
                }
#endif
                int v = 0;
                for (; v <= n - 8; v += 8) {
                    for (int j = v; j < v + 8; ++j)
                        target[j] = min(target[j], T(base + row[j]));
                }
                for (; v < n; ++v) target[v] = min(target[v], T(base + row[v]));
            } else {
                for (int i = 0; i < count; ++i) {
                    int v = columns[i];
                    T next = base + row[v];
                    target[v] = min(target[v], next);
                }
            }
        }
    }
    return dist;
}

#endif

/**
 * @brief 全頂点対最短距離(Floyd–Warshall法)
 */
