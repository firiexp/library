#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHROMATIC_NUMBER_CPP

int chromatic_number(int n, const vector<pair<int, int>> &edges) {
    assert(0 <= n && n <= 30);
    if (edges.empty()) return n == 0 ? 0 : 1;
    vector<uint32_t> neighbors(n);
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        neighbors[u] |= 1U << v;
        neighbors[v] |= 1U << u;
    }

    uint32_t full = (1U << n) - 1;
    vector<int> independent_count((size_t)full + 1);
    independent_count[0] = 1;
    for (uint32_t mask = 1; mask <= full; ++mask) {
        int v = __builtin_ctz(mask);
        uint32_t rest = mask & (mask - 1);
        independent_count[mask] = independent_count[rest] + independent_count[rest & ~neighbors[v]];
    }
    int total_independent = independent_count[full];
    vector<int> coefficient(total_independent + 1);
    for (uint32_t mask = 0; mask <= full; ++mask) {
        coefficient[independent_count[mask]] += __builtin_parity(full ^ mask) ? -1 : 1;
    }

    constexpr uint64_t primes[] = {
        2147483647, 2147483629, 2147483587, 2147483579, 2147483563,
        2147483549, 2147483543, 2147483497, 2147483489, 2147483477,
        2147483423, 2147483399, 2147483353, 2147483323, 2147483269,
        2147483249, 2147483237, 2147483179, 2147483171, 2147483137,
        2147483123, 2147483077, 2147483069, 2147483059, 2147483053,
        2147483033, 2147483029, 2147482951, 2147482949, 2147482943
    };
    int answer = n, certified_bits = 0;
    int count_bits = 32 - __builtin_clz((uint32_t)total_independent);
    for (uint64_t mod : primes) {
        vector<uint64_t> covers(answer);
        for (int count = 1; count <= total_independent; ++count) {
            int coeff = coefficient[count];
            if (coeff == 0) continue;
            uint64_t term = coeff >= 0 ? (uint64_t)coeff : mod - (uint64_t)(-coeff);
            for (int k = 1; k < answer; ++k) {
                term = term * (uint64_t)count % mod;
                covers[k] += term;
            }
        }
        for (int k = 1; k < answer; ++k) {
            if (covers[k] % mod != 0) {
                answer = k;
                break;
            }
        }
        certified_bits += 30;
        if (certified_bits >= count_bits * (answer - 1)) break;
    }
    return answer;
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
