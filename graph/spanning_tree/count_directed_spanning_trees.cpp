#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_DIRECTED_SPANNING_TREES_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_DIRECTED_SPANNING_TREES_CPP

#include "../../math/modular/modint.cpp"
#include "../internal/scc_decompose.cpp"
#include "../../util/internal/simd.cpp"

struct DirectedSpanningTreeEdge {
    int from, to;
    mint weight = 1;
};

namespace directed_spanning_tree_detail {
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("avx2")))
inline void update(ull *dst, const mint *src, unsigned x, int n) {
    using Vec = ull __attribute__((vector_size(32)));
    int k = 0;
    for (; n - k >= 4; k += 4) {
        Vec t;
        __builtin_memcpy(&t, dst + k, sizeof(t));
        Vec y = {src[k].val, src[k + 1].val, src[k + 2].val, src[k + 3].val};
        t += y * ull(x);
        __builtin_memcpy(dst + k, &t, sizeof(t));
    }
    for (; k < n; ++k) dst[k] += ull(x) * src[k].val;
}
#endif

inline mint determinant(int n, mint *a) {
    constexpr unsigned p = mint::get_mod();
    constexpr ull b = p - 1, batch = b ? (~0ULL - b) / (b * b) : 1;
    vector<ull> w(n);
    vector<int> end(n), perm(n);
    vector<mint *> pivot(n);
    mint det = 1;
    for (int i = 0; i < n; ++i, a += n) {
        int j = 0, high = n;
        while (j < n && !a[j].val) ++j;
        while (high > j && !a[high - 1].val) --high;
        for (int k = j; k < high; ++k) w[k] = a[k].val;
        ull left = batch;
        for (; j < high; ++j) {
            unsigned x = w[j] % p;
            if (!x) continue;
            if (!pivot[j]) {
                mint y;
                y.val = x;
                det *= y;
                perm[i] = j;
                pivot[j] = a;
                int r = high;
                while (r > j + 1 && w[r - 1] % p == 0) --r;
                end[j] = r;
                if (r > j + 1) {
                    ull factor = p - y.inv().val;
                    for (int k = j + 1; k < r; ++k) a[k].val = w[k] % p * factor % p;
                }
                break;
            }
            if (end[j] == j + 1) continue;
            if (high < end[j]) {
                fill(w.begin() + high, w.begin() + end[j], 0);
                high = end[j];
            }
            if (!left) {
                for (int k = j + 1; k < high; ++k) w[k] %= p;
                left = batch;
            }
            --left;
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
            if (FIRIEXP_SIMD_HAS_AVX2() && end[j] - j > 8) {
                update(w.data() + j + 1, pivot[j] + j + 1, x, end[j] - j - 1);
                continue;
            }
#endif
            for (int k = j + 1; k < end[j]; ++k) w[k] += ull(x) * pivot[j][k].val;
        }
        if (j == high) return 0;
    }
    for (int i = 0; i < n; ++i) while (perm[i] != i) {
        swap(perm[i], perm[perm[i]]);
        det = -det;
    }
    return det;
}
}

inline mint count_directed_spanning_trees(int n, int root, const vector<DirectedSpanningTreeEdge> &edges) {
    assert(n >= 1 && 0 <= root && root < n);
    for ([[maybe_unused]] const auto &edge : edges)
        assert(0 <= edge.from && edge.from < n && 0 <= edge.to && edge.to < n);
    if (n == 1) return 1;
    if (edges.size() < size_t(n - 1)) return 0;
    struct Graph {
        vector<size_t> start;
        vector<int> elist;
    } g;
    g.start.resize(size_t(n) + 1);
    vector<mint> diagonal(n);
    for (auto [u, v, w] : edges) {
        if (u == v || v == root || !w.val) continue;
        ++g.start[v];
        diagonal[v] += w;
    }
    for (int i = 0; i < n; ++i) if (i != root && !g.start[i]) return 0;
    for (int i = 0; i < n; ++i) g.start[i + 1] += g.start[i];
    if (1ULL * n * n <= 4ULL * g.start[n]) {
        int s = n - 1;
        vector<mint> a(size_t(s) * s);
        for (int v = 0; v < n; ++v) {
            if (v == root) continue;
            int i = v - (v > root);
            a[size_t(i) * s + i] = diagonal[v];
        }
        bool incoming = false;
        for (auto [u, v, w] : edges) {
            if (u == v || v == root) continue;
            int i = v - (v > root);
            auto row = a.data() + size_t(i) * s;
            if (u == root) incoming |= w.val != 0;
            else row[u - (u > root)] -= w;
        }
        if (!incoming) return 0;
        auto reaches = [&](bool transpose) {
            vector<int> queue(s);
            vector<char> seen(s);
            seen[0] = true;
            int count = 1;
            for (int k = 0; k < count && count < s; ++k) {
                size_t i = queue[k];
                for (size_t j = 0; j < size_t(s); ++j) {
                    if (!seen[j] && a[transpose ? j * s + i : i * s + j].val) {
                        seen[j] = true;
                        queue[count++] = j;
                    }
                }
            }
            return count == s;
        };
        if (reaches(false) && reaches(true)) return directed_spanning_tree_detail::determinant(s, a.data());
    }
    g.elist.resize(g.start[n]);
    vector<mint> weight(g.start[n]);
    for (auto [u, v, w] : edges) {
        if (u == v || v == root || !w.val) continue;
        size_t pos = --g.start[v];
        g.elist[pos] = u;
        weight[pos] = w;
    }

    vector<int> index, order, cmp;
    int count = scc_detail::decompose(g, index, order, cmp);
    vector<int> start(size_t(count) + 1);
    vector<int> entry(count, -1);
    for (auto [u, v, w] : edges) if (cmp[u] != cmp[v] && w.val) {
        int &x = entry[cmp[v]];
        if (x == -1) x = v;
        else if (x != v) x = -2;
    }
    entry[cmp[root]] = root;
    if (find(entry.begin(), entry.end(), -1) != entry.end()) return 0;
    index.resize(n);
    for (int c : cmp) ++start[c];
    for (int i = 0; i < count; ++i) start[i + 1] += start[i];
    for (int v = n - 1; v >= 0; --v) order[--start[cmp[v]]] = v;

    vector<mint> a;
    mint answer = 1;
    for (int c = 0; c < count; ++c) {
        if (c == cmp[root]) continue;
        int s = start[c + 1] - start[c];
        if (s == 1) {
            answer *= diagonal[order[start[c]]];
            continue;
        }
        mint diag = 1, cycle = 1;
        bool simple = true;
        for (int i = start[c]; i < start[c + 1] && simple; ++i) {
            int v = order[i], prev = -1;
            mint sum = 0;
            for (size_t j = g.start[v]; j < g.start[v + 1]; ++j) {
                int u = g.elist[j];
                if (cmp[u] != c) continue;
                if (prev >= 0 && prev != u) { simple = false; break; }
                prev = u;
                sum += weight[j];
            }
            diag *= diagonal[v];
            cycle *= sum;
        }
        if (simple) {
            answer *= diag - cycle;
            continue;
        }
        int omit = entry[c];
        if (omit >= 0) {
            mint sum = 0;
            for (size_t j = g.start[omit]; j < g.start[omit + 1]; ++j)
                if (cmp[g.elist[j]] != c) sum += weight[j];
            answer *= sum;
            if (!answer.val) return 0;
        }
        s = 0;
        for (int i = start[c]; i < start[c + 1]; ++i) {
            int v = order[i];
            if (v == omit) continue;
            order[start[c] + s] = v;
            index[v] = s++;
        }
        a.assign(min<ull>(1ULL * s * s, numeric_limits<size_t>::max()), mint(0));
        for (int i = 0; i < s; ++i) {
            int v = order[start[c] + i];
            auto row = a.data() + size_t(i) * s;
            row[i] = diagonal[v];
            for (size_t j = g.start[v]; j < g.start[v + 1]; ++j) {
                int u = g.elist[j];
                if (cmp[u] == c && u != omit) row[index[u]] -= weight[j];
            }
        }
        answer *= directed_spanning_tree_detail::determinant(s, a.data());
        if (!answer.val) return 0;
    }
    return answer;
}

#endif

/**
 * @brief 有向グラフの全域木数
 */
