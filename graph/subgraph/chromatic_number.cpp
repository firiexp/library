#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP

namespace chromatic_number_detail {
static_assert(numeric_limits<int>::digits >= 31);

int bits(uint32_t mask) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcount(mask);
#else
    int count = 0;
    for (; mask; mask &= mask - 1) ++count;
    return count;
#endif
}

int inclusion_exclusion(int n, const uint32_t *neighbors, int answer) {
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

int solve(int n, const uint32_t *neighbors, unsigned budget) {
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

ChromaticNumberBounds randomized_chromatic_bounds(int n, const vector<pair<int, int>> &edges,
                                                  int trials = 16, uint64_t seed = 0) {
    assert(n >= 0 && trials >= 1);
    vector<vector<int>> adj(n);
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    mt19937_64 rng(seed);
    ChromaticNumberBounds best{n, {}, {}};
    for (int trial = 0; trial < trials; ++trial) {
        vector<int> color(n, -1), clique;
        vector<set<int>> forbidden(n);
        vector<uint64_t> priority(n);
        priority_queue<tuple<int, int, uint64_t, int>> queue;
        auto enqueue = [&](int v) {
            int degree = trial % 2 == 0 ? (int)adj[v].size() : 0;
            queue.emplace((int)forbidden[v].size(), degree, priority[v], v);
        };
        for (int v = 0; v < n; ++v) {
            priority[v] = rng();
            enqueue(v);
        }

        int colored = 0, used = 0;
        while (colored < n) {
            int v = get<3>(queue.top());
            queue.pop();
            if (color[v] != -1) continue;
            int c = 0;
            for (int blocked : forbidden[v]) {
                if (blocked != c) break;
                ++c;
            }
            if (c == colored) clique.push_back(v);
            color[v] = c;
            ++colored;
            used = max(used, c + 1);
            for (int u : adj[v]) {
                if (color[u] == -1 && forbidden[u].insert(c).second) enqueue(u);
            }
        }
        if (trial == 0 || used < best.color_count) {
            best.color_count = used;
            best.color = move(color);
        }
        if (clique.size() > best.clique.size()) best.clique = move(clique);
        if ((int)best.clique.size() == best.color_count) break;
    }
    return best;
}

#endif

/**
 * @brief 無向グラフの彩色数
 */
