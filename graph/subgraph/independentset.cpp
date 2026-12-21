#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_INDEPENDENTSET_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_INDEPENDENTSET_CPP

class IndependentSet {
    int n;
    vector<ull> adj;

#if defined(__GNUC__) || defined(__clang__)
    static int high(ull x) { return 63 - __builtin_clzll(x); }
    static int low(ull x) { return __builtin_ctzll(x); }
#else
    static int high(ull x) {
        int i = 0;
        while (x > 1) {
            ++i;
            x >>= 1;
        }
        return i;
    }
    static int low(ull x) { return high(x & -x); }
#endif

    bool is_clique(ull vertices) const {
        while (vertices) {
            int v = low(vertices);
            vertices &= vertices - 1;
            if (vertices & ~adj[v]) return false;
        }
        return true;
    }

    void search(ull candidates, int size, ull taken, pair<int, ull> &best) const {
        unsigned char order[64];
        ull starts = 0, upper = taken;
        int count = 0, len = 0;
        for (ull rest = candidates; rest;) {
            ull clique = 0, options = rest;
            int start = len;
            while (options) {
                int v = low(options);
                order[len++] = v;
                clique |= options & -options;
                options &= adj[v];
            }
            int v = order[len - 1];
            upper |= 1ull << v;
            if (!(adj[v] & candidates & ~clique)) {
                taken |= 1ull << v;
                ++size;
                candidates ^= clique;
                len = start;
            } else {
                starts |= rest & -rest;
                ++count;
            }
            rest ^= clique;
        }

        while (len) {
            int limit = size + count;
            if (limit < best.first || (limit == best.first && upper <= best.second)) return;
            int v = order[--len];
            ull bit = 1ull << v;
            candidates ^= bit;
            ull remaining = candidates & ~adj[v];
            if (remaining == candidates) {
                taken |= bit;
                ++size;
            } else {
                search(remaining, size + 1, taken | bit, best);
                upper ^= bit;
            }
            if (starts & bit) --count;
            else upper |= 1ull << order[len - 1];
        }
        best = max(best, pair<int, ull>{size, taken});
    }

public:
    explicit IndependentSet(int n) : n(n), adj(n) {
        assert(0 <= n && n <= 64);
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return;
        adj[u] |= 1ull << v;
        adj[v] |= 1ull << u;
    }

    pair<int, ull> maximum_independent_set() const {
        ull candidates = n == 64 ? ~0ull : (1ull << n) - 1;
        pair<int, ull> result = {0, 0};
        for (ull todo = candidates; todo;) {
            int v = high(todo);
            ull bit = 1ull << v;
            ull neighbors = adj[v] & candidates;
            if (neighbors < bit && is_clique(neighbors)) {
                result.second |= bit;
                ++result.first;
                candidates ^= neighbors | bit;
            }
            todo = candidates & (bit - 1);
        }

        while (candidates) {
            ull reach = candidates & -candidates, component = 0;
            do {
                int v = low(reach);
                component |= 1ull << v;
                reach = (reach | adj[v]) & candidates & ~component;
            } while (reach && (component | reach) != candidates);
            component |= reach;
            pair<int, ull> best{0, 0};
            search(component, 0, 0, best);
            result.first += best.first;
            result.second |= best.second;
            candidates ^= component;
        }
        return result;
    }
};

#endif

/**
 * @brief 最大独立集合(Maximum Independent Set)
 */
