#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_COUNT_C4_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_COUNT_C4_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace count_c4_detail {

using Word = unsigned long long;

inline int common(const Word *a, const Word *b, int len) {
    int count = 0;
    for (int i = 0; i < len; ++i) {
        Word x = a[i] & b[i];
        x -= (x >> 1) & 0x5555555555555555ULL;
        x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
        x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
        count += (x * 0x0101010101010101ULL) >> 56;
    }
    return count;
}

inline unsigned sum_table(const Word *a, const int *table, int len) {
    unsigned result = 0;
    for (int i = 0; i < len; ++i, table += 256) {
        Word x = a[i];
        for (int j = 0; j < 16; ++j, x >>= 4)
            result += table[j * 16 + (x & 15)];
    }
    return result;
}

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("popcnt")))
inline int common_fast(const Word *a, const Word *b, int len) {
    int count = 0;
    for (int i = 0; i < len; ++i) count += __builtin_popcountll(a[i] & b[i]);
    return count;
}

__attribute__((target("avx2")))
inline unsigned sum_fast(const Word *a, const int *val, int len) {
    const __m256i bits = _mm256_setr_epi32(1, 2, 4, 8, 16, 32, 64, 128);
    __m256i s0 = _mm256_setzero_si256(), s1 = s0;
    for (int i = 0; i < len; ++i, val += 64) {
        Word x = a[i];
        if (!x) continue;
        for (int k = 0; k < 64; k += 16, x >>= 16) {
            __m256i m0 = _mm256_cmpeq_epi32(_mm256_and_si256(_mm256_set1_epi32(int(x)), bits), bits);
            __m256i m1 = _mm256_cmpeq_epi32(_mm256_and_si256(_mm256_set1_epi32(int(x >> 8)), bits), bits);
            s0 = _mm256_add_epi32(s0, _mm256_and_si256(m0, _mm256_loadu_si256((const __m256i *)(val + k))));
            s1 = _mm256_add_epi32(s1, _mm256_and_si256(m1, _mm256_loadu_si256((const __m256i *)(val + k + 8))));
        }
    }
    __m256i s = _mm256_add_epi32(s0, s1);
    __m128i h = _mm_add_epi32(_mm256_castsi256_si128(s), _mm256_extracti128_si256(s, 1));
    h = _mm_add_epi32(h, _mm_shuffle_epi32(h, 0x4e));
    h = _mm_add_epi32(h, _mm_shuffle_epi32(h, 0xb1));
    return unsigned(_mm_cvtsi128_si32(h));
}
#endif

inline long long dense(int n, const vector<pair<int, int>>& edges, long long *ans = nullptr,
                       const int *mult = nullptr, int levels = 1) {
    int len = (n + 63) / 64;
    vector<Word> adj(size_t(n) * len * levels);
    auto row = [&](int u, int bit = 0) { return adj.data() + (size_t(u) * levels + bit) * len; };
    vector<unsigned> sq(n);
    for (int i = 0; i < int(edges.size()); ++i) {
        auto [u, v] = edges[i];
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        assert(mult || (row(u)[v / 64] >> (v % 64) & 1) == 0);
        int x = mult ? mult[i] : 1;
        sq[u] += x * x;
        sq[v] += x * x;
        for (int b = 0; x; x >>= 1, ++b) {
            if (!(x & 1)) continue;
            row(u, b)[v / 64] |= 1ULL << (v % 64);
            row(v, b)[u / 64] |= 1ULL << (u % 64);
        }
    }
    auto intersect = common;
    auto dot = sum_table;
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_POPCNT()) intersect = common_fast;
    if (FIRIEXP_SIMD_HAS_AVX2()) dot = sum_fast;
#endif
    if (!ans) {
        unsigned long long total = 0;
        for (int u = 0; u < n; ++u) {
            for (int w = 0; w < u; ++w) {
                int k = intersect(row(u), row(w), len);
                total += 1LL * k * (k - 1) / 2;
            }
        }
        return total / 2;
    }

    vector<int> val(len * 64), table(dot == sum_table ? len * 256 : 0);
    for (int i = 0; i < int(edges.size()); ) {
        int u = edges[i].first;
        fill(val.begin(), val.end(), 0);
        for (int a = 0; a < levels; ++a) {
            for (int b = 0; b < levels; ++b) {
                for (int w = 0; w < n; ++w)
                    val[w] += intersect(row(u, a), row(w, b), len) << (a + b);
            }
        }
        val[u] = 0;
        if (!table.empty()) {
            for (int k = 0; k < len * 64; k += 4) {
                auto t = table.data() + k * 4;
                for (int b = 0; b < 4; ++b)
                    for (int j = 0; j < 1 << b; ++j) t[j + (1 << b)] = t[j] + val[k + b];
            }
        }
        const int *data = table.empty() ? val.data() : table.data();
        for (; i < int(edges.size()) && edges[i].first == u; ++i) {
            int v = edges[i].second;
            unsigned sum = 0;
            for (int b = 0; b < levels; ++b) sum += dot(row(v, b), data, len) << b;
            unsigned x = mult[i];
            ans[i] = sum - x * (sq[v] - x * x);
        }
    }
    return 0;
}

template<bool each, bool multi = false>
inline long long sparse(int n, const vector<pair<int, int>> &edges, const int *mult, long long *ans) {
    vector<int> rank(n);
    vector<unsigned> start(size_t(n) + 1);
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        ++rank[u];
        ++rank[v];
    }
    for (int d : rank) {
        assert(d < n);
        if (d >= 2) ++start[d + 1];
    }
    partial_sum(start.begin(), start.end(), start.begin());
    int count = start[n];
    if (count < 4) return 0;
    vector<unsigned> end(size_t(count) + 1);
    for (int &d : rank) {
        if (d < 2) {
            d = -1;
            continue;
        }
        int r = start[d]++;
        end[r + 1] = d;
        d = r;
    }
    partial_sum(end.begin(), end.end(), end.begin());
    start = end;
    struct Total { int to; };
    struct Simple { int to, id; unsigned sum; };
    struct Weighted { int to, id, weight; long long sum; };
    using Arc = conditional_t<multi, Weighted, conditional_t<each, Simple, Total>>;
    vector<Arc> adj(end[count]);
    for (int i = 0; i < int(edges.size()); ++i) {
        int u = rank[edges[i].first], v = rank[edges[i].second];
        if (u < 0 || v < 0) continue;
        if (u < v) swap(u, v);
        auto &a = adj[end[u]++];
        a.to = v;
        if constexpr (each) a.id = i;
        if constexpr (multi) a.weight = mult[i];
    }

    using T = conditional_t<multi, long long, int>;
    vector<int> roots(count, -1);
    vector<T> paths(count);
    long long total = 0;
    auto weight = [](const Arc &a) -> T {
        if constexpr (multi) return a.weight;
        else return 1;
    };
    for (int u = 0; u < count; ++u) {
        bool shared = false;
        unsigned scan = end[u] - start[u] < 2 ? end[u] : start[u];
        for (unsigned i = scan; i < end[u]; ++i) {
            int v = adj[i].to;
            T x = weight(adj[i]);
            for (unsigned j = start[v]; j < end[v]; ++j) {
                int w = adj[j].to;
                if (roots[w] == u) {
                    if constexpr (each) shared = true;
                    else total += paths[w];
                } else {
                    roots[w] = u;
                    paths[w] = 0;
                }
                paths[w] += x * weight(adj[j]);
            }
        }
        for (unsigned i = start[u]; i < end[u]; ++i) {
            int v = adj[i].to;
            auto &a = adj[end[v]];
            a = adj[i];
            a.to = u;
            if constexpr (each) {
                if (shared) {
                    T x = weight(a);
                    long long sum = 0;
                    for (unsigned j = start[v]; j < end[v]; ++j) {
                        T y = weight(adj[j]), other = paths[adj[j].to] - x * y;
                        sum += other * y;
                        adj[j].sum += other * x;
                    }
                    adj[i].sum += sum;
                }
            }
            ++end[v];
        }
    }
    if constexpr (each) {
        for (int u = 0; u < count; ++u)
            for (unsigned j = start[u]; j < end[u]; ++j) ans[adj[j].id] += adj[j].sum;
    }
    return total;
}

}

inline long long count_c4(int n, const vector<pair<int, int>>& edges) {
    assert(n >= 0 && edges.size() <= size_t(INT32_MAX));
    if (edges.size() < 4) return 0;
    if (1LL * n * n <= 16LL * int(edges.size()))
        return count_c4_detail::dense(n, edges);
    return count_c4_detail::sparse<false>(n, edges, nullptr, nullptr);
}

inline vector<long long> count_c4_per_edge(int n, const vector<pair<int, int>>& edges) {
    assert(n >= 0 && edges.size() <= size_t(INT32_MAX));
    int m = edges.size();
    if (m < 4) return vector<long long>(m);
    int limit = 0;
    vector<int> group(m), mult;
    vector<pair<int, int>> simple;
    simple.reserve(m);
    mult.reserve(m);
    {
        vector<int> head(n, -1), last(n, -1);
        for (int i = 0; i < m; ++i) {
            auto [u, v] = edges[i];
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            if (u > v) swap(u, v);
            group[i] = head[u];
            head[u] = i;
        }
        for (int u = 0; u < n; ++u) {
            int first = simple.size();
            for (int i = head[u]; i != -1; ) {
                int next = group[i];
                int v = max(edges[i].first, edges[i].second);
                if (last[v] < first) {
                    last[v] = simple.size();
                    simple.emplace_back(u, v);
                    mult.push_back(0);
                }
                group[i] = last[v];
                limit = max(limit, ++mult[group[i]]);
                i = next;
            }
        }
    }
    if (simple.size() < 4) return vector<long long>(m);

    vector<long long> count(simple.size());
    int levels = 1;
    while ((1U << levels) <= unsigned(limit)) ++levels;
    long long k = simple.size();
    if (n <= 65535 / limit / limit && 1LL * n * n <= 12 * k &&
        1LL * n * n * levels * levels <= 32 * k) {
        count_c4_detail::dense(n, simple, count.data(), mult.data(), levels);
    } else if (limit == 1) {
        count_c4_detail::sparse<true>(n, simple, nullptr, count.data());
    } else {
        count_c4_detail::sparse<true, true>(n, simple, mult.data(), count.data());
    }
    vector<long long> answer(m);
    for (int i = 0; i < m; ++i) answer[i] = count[group[i]];
    return answer;
}

/**
 * @brief 無向グラフの長さ4の閉路数
 */

#endif
