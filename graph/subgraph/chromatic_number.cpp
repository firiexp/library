#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP

#include "../internal/csr.cpp"

namespace chromatic_number_detail {
static_assert(numeric_limits<int>::digits >= 31);

inline int bits(uint32_t mask) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcount(mask);
#else
    int count = 0;
    for (; mask; mask &= mask - 1) ++count;
    return count;
#endif
}

inline int inclusion_exclusion(int n, const uint32_t *neighbors, int answer) {
    assert(0 <= n && n <= 30);
    assert(0 <= answer && answer <= n);
    int high = 0;
    size_t large_limit = 0, choose = 1;
    while (choose < (1u << (n - high))) {
        large_limit += choose;
        choose = choose * (n - high) / (high + 1);
        ++high;
    }
    int low = n - high;
    unsigned lower = 1u << low, upper = 1u << high;
    vector<int> independent(lower), coefficient(lower + 1), large;
    large.reserve(large_limit);
    independent[0] = 1;
    for (int i = 0; i < low; ++i)
        for (unsigned mask = 0; mask < (1u << i); ++mask)
            independent[mask | (1u << i)] = independent[mask] + independent[mask & ~neighbors[i]];
    vector<uint32_t> blocked(upper);
    for (int i = 0; i < high; ++i)
        for (unsigned mask = 0; mask < (1u << i); ++mask)
            blocked[mask | (1u << i)] = blocked[mask] | neighbors[low + i];
    vector<int> count(upper);
    for (unsigned s = 0; s < lower; ++s) {
        for (unsigned t = 0; t < upper; ++t)
            count[t] = (blocked[t] & (t << low)) ? 0 : independent[s & ~blocked[t]];
        for (unsigned step = 1; step < upper; step *= 2)
            for (unsigned i = 0; i < upper; i += 2 * step)
                for (unsigned j = i; j < i + step; ++j) count[j + step] += count[j];
        for (unsigned t = 0; t < upper; ++t) {
            int sign = (bits(s | (t << low)) & 1) ? -1 : 1;
            if ((unsigned)count[t] <= lower) coefficient[count[t]] += sign;
            else large.push_back(sign * count[t]);
        }
    }

    constexpr uint64_t primes[] = {
        2147483647, 2147483629, 2147483587, 2147483579, 2147483563,
        2147483549, 2147483543, 2147483497, 2147483489, 2147483477,
        2147483423, 2147483399, 2147483353, 2147483323, 2147483269,
        2147483249, 2147483237, 2147483179, 2147483171, 2147483137,
        2147483123, 2147483077, 2147483069, 2147483059, 2147483053,
        2147483033, 2147483029, 2147482951, 2147482949, 2147482943
    };
    int certified = 0;
    for (uint64_t mod : primes) {
        vector<uint64_t> covers(answer);
        auto add = [&](int count, int coeff) {
            uint64_t term = coeff >= 0 ? uint64_t(coeff) : mod - uint64_t(-coeff);
            for (int k = 1; k < answer; ++k) {
                term = term * count % mod;
                covers[k] += term;
            }
        };
        for (unsigned count = 1; count <= lower; ++count)
            if (coefficient[count]) add(count, coefficient[count]);
        for (int x : large) add(abs(x), x < 0 ? -1 : 1);
        for (int k = 1; k < answer; ++k) {
            if (covers[k] % mod) {
                answer = k;
                break;
            }
        }
        certified += 30;
        if (certified >= n * (answer - 1)) break;
    }
    return answer;
}

inline int solve(int n, const uint32_t *neighbors, unsigned budget) {
    assert(0 <= n && n <= 30);
    int best = n;
    uint32_t blocked[30] = {};
    int score[30];
    for (int i = 0; i < n; ++i) score[i] = bits(neighbors[i]);
    auto search = [&](auto &self, uint32_t left, int used) -> bool {
        if (!budget) return false;
        --budget;
        if (used >= best) return true;
        if (!left) {
            best = used;
            return true;
        }
        int v = -1;
        for (int i = 0; i < n; ++i)
            if ((left >> i & 1) && (v < 0 || score[i] > score[v])) v = i;
        left ^= 1u << v;
        uint32_t skip = 0;
        for (int c = 0; c <= used && c + 1 < best; ++c) {
            if ((skip >> c & 1) || (blocked[c] >> v & 1)) continue;
            for (int d = c + 1; d < used; ++d)
                if (!((blocked[c] ^ blocked[d]) & left)) skip |= 1u << d;
            uint32_t changed = neighbors[v] & left & ~blocked[c];
            blocked[c] |= changed;
            for (int i = 0; i < n; ++i)
                if (changed >> i & 1) score[i] += n;
            if (!self(self, left, max(used, c + 1))) return false;
            for (int i = 0; i < n; ++i)
                if (changed >> i & 1) score[i] -= n;
            blocked[c] ^= changed;
        }
        return true;
    };
    if (search(search, (1u << n) - 1, 0)) return best;
    return inclusion_exclusion(n, neighbors, best);
}
}

inline int chromatic_number(int n, const vector<pair<int, int>> &edges) {
    assert(0 <= n && n <= 30);
    if (edges.empty()) return n == 0 ? 0 : 1;
    uint32_t neighbors[30] = {};
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        neighbors[u] |= 1U << v;
        neighbors[v] |= 1U << u;
    }
    return chromatic_number_detail::solve(n, neighbors, (1u << n) / 128 + n * n);
}

struct ChromaticNumberBounds {
    int color_count;
    vector<int> color, clique;
};

inline ChromaticNumberBounds randomized_chromatic_bounds(int n, const vector<pair<int, int>> &edges,
                                                  int trials = 16, uint64_t seed = 0) {
    assert(n >= 0 && trials >= 1);
    if (!n) {
        assert(edges.empty());
        return {0, {}, {}};
    }
    mt19937_64 rng(seed);
    if (edges.empty()) {
        int v = 0;
        uint64_t highest = 0;
        for (int i = 0; i < n; ++i) {
            uint64_t priority = rng();
            if (priority >= highest) {
                v = i;
                highest = priority;
            }
        }
        return {1, vector<int>(n), {v}};
    }
    assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
    assert(all_of(edges.begin(), edges.end(), [&](auto edge) {
        auto [u, v] = edge;
        return 0 <= u && u < n && 0 <= v && v < n && u != v;
    }));
    graph_detail::CSR<graph_detail::CSRKind::undirected> adj(n, edges);
    vector<size_t> offset(size_t(n) + 1);
    for (int v = 0; v < n; ++v)
        offset[v + 1] = offset[v] + (adj.start[v + 1] - adj.start[v]) / 64 + 1;

    ChromaticNumberBounds best{n, {}, {}};
    vector<int> heap(size_t(n) + 1), pos(n), clique;
    clique.reserve(n);
    vector<tuple<int, int, uint64_t, int>> key(n);
    vector<uint64_t> forbidden(offset[n]);
    for (int trial = 0; trial < trials; ++trial) {
        vector<int> color(n, -1);
        clique.clear();
        fill(forbidden.begin(), forbidden.end(), 0);
        set<pair<int, int>> large;
        int count = 0;
        auto raise = [&](int v) {
            int i = pos[v] ? pos[v] : ++count;
            while (i > 1 && key[heap[i / 2]] < key[v]) {
                heap[i] = heap[i / 2];
                pos[heap[i]] = i;
                i /= 2;
            }
            heap[i] = v;
            pos[v] = i;
        };
        int first = 0;
        for (int v = 0; v < n; ++v) {
            int degree = trial % 2 == 0 ? adj.start[v + 1] - adj.start[v] : 0;
            key[v] = {0, degree, rng(), v};
            pos[v] = 0;
            if (key[first] < key[v]) first = v;
        }
        raise(first);
        int used = 0;
        for (int left = n; left; --left) {
            if (!count) {
                for (int v = 0; v < n; ++v) {
                    if (color[v] != -1) continue;
                    if (adj.start[v] == adj.start[v + 1]) {
                        color[v] = 0;
                        --left;
                    } else raise(v);
                }
                if (!count) break;
            }
            int v = heap[1], last = heap[count--], i = 1;
            while (i <= count / 2) {
                int j = 2 * i;
                if (j < count && key[heap[j]] < key[heap[j + 1]]) ++j;
                if (key[heap[j]] < key[last]) break;
                heap[i] = heap[j];
                pos[heap[i]] = i;
                i = j;
            }
            heap[i] = last;
            pos[last] = i;
            int c = 0;
            while ((forbidden[offset[v] + c / 64] >> (c % 64)) & 1) ++c;
            if (c == n - left) clique.push_back(v);
            color[v] = c;
            used = max(used, c + 1);
            if (trial && used >= best.color_count && used <= n - left) break;
            for (int e = adj.start[v]; e < adj.start[v + 1]; ++e) {
                int u = adj.elist[e];
                if (color[u] != -1) continue;
                size_t index = offset[u] + c / 64;
                if (index < offset[u + 1]) {
                    uint64_t bit = uint64_t(1) << (c % 64);
                    if (forbidden[index] & bit) continue;
                    forbidden[index] |= bit;
                } else if (!large.emplace(u, c).second) continue;
                ++get<0>(key[u]);
                raise(u);
            }
        }
        if (trial == 0 || used < best.color_count) {
            best.color_count = used;
            best.color = move(color);
        }
        if (clique.size() > best.clique.size()) best.clique = clique;
        if ((int)best.clique.size() == best.color_count) break;
    }
    return best;
}

#endif

/**
 * @brief 無向グラフの彩色数
 */
