#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_TWOSAT_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_TWOSAT_CPP

#include "offline_reachability.cpp"

struct TwoSAT {
    struct SCC {
        int n = 0;
        vector<pair<int, int>> edges;
        vector<int> cmp;

        int operator[](int k) const {
            assert(0 <= k && k < (int)cmp.size());
            return cmp[k];
        }
    };

    int n;
    SCC scc;
    explicit TwoSAT(int n, int clauses = 0) : n(n) {
        assert(0 <= n && n <= numeric_limits<int>::max() / 2);
        assert(0 <= clauses && clauses <= numeric_limits<int>::max() / 2);
        scc.n = 2 * n;
        scc.edges.reserve(2 * clauses);
    }

    int negate(int v) const {
        assert(0 <= v && v < scc.n);
        if (v >= 2 * n) return v ^ 1;
        return v < n ? v + n : v - n;
    }

    vector<int> build() {
        vector<int> active, seen;
        scc_detail::decompose(scc_detail::CSR(scc.n, scc.edges), active, seen, scc.cmp);
        return assignment();
    }

    optional<vector<int>> classify() {
        if (scc.edges.empty()) return vector<int>(n, -1);
        reachability_detail::DAG dag;
        vector<int> result;
        {
            scc_detail::CSR g(scc.n, scc.edges);
            vector<int> active, seen;
            int k = scc_detail::decompose(g, active, seen, scc.cmp);
            result = assignment();
            if ((int)result.size() != n) return nullopt;
            scc_detail::build_dag(g, scc.edges, scc.cmp, k, seen, dag);
        }
        int k = int(dag.size());
        vector<int> opposite(k);
        for (int i = 0; i < scc.n; ++i) opposite[scc[i]] = scc[negate(i)];
        enum State : unsigned char { flexible, fixed_false, unknown };
        vector<State> forced(k, flexible);
        for (int c = k - 1; c >= 0; --c) {
            if (c > opposite[c]) continue;
            int false_child = -1, last_negation = -1;
            for (int u : dag[c]) {
                if (u == opposite[c] || forced[u] == fixed_false) {
                    forced[c] = fixed_false;
                    break;
                }
                if (u < opposite[u]) {
                    if (false_child < 0) false_child = u;
                    else forced[c] = unknown;
                } else last_negation = max(last_negation, opposite[u]);
            }
            if (forced[c] == flexible && false_child >= 0) {
                forced[c] = false_child > last_negation ? forced[false_child] : unknown;
            }
        }
        vector<pair<int, int>> queries;
        queries.reserve(n);
        for (int i = 0; i < n; ++i) {
            int from = result[i] ? i + n : i;
            State state = forced[scc[from]];
            if (state == flexible) result[i] = -1;
            if (state == unknown) queries.emplace_back(from, negate(from));
        }
        if (queries.empty()) return result;
        auto reachable = reachability_detail::solve(dag, scc.cmp, queries);
        for (int i = 0; i < (int)queries.size(); ++i) {
            if (!reachable[i]) result[queries[i].first % n] = -1;
        }
        return result;
    }

    void at_most_one(const vector<int>& literals) {
        assert(literals.size() <= size_t(numeric_limits<int>::max()));
        assert(all_of(literals.begin(), literals.end(), [&](int x) { return 0 <= x && x < scc.n; }));
        int k = int(literals.size());
        if (k < 2) return;
        if (k == 2) {
            add_if(literals[0], negate(literals[1]));
            return;
        }
        assert(k - 1 <= (numeric_limits<int>::max() - scc.n) / 2);
        int prefix = scc.n;
        scc.n += 2;
        add_if(literals[0], prefix);
        for (int i = 1; i + 1 < k; ++i) {
            int next = scc.n;
            scc.n += 2;
            add_if(literals[i], next);
            add_if(prefix, next);
            add_if(literals[i], negate(prefix));
            prefix = next;
        }
        add_if(literals.back(), negate(prefix));
    }

    void at_most_one(initializer_list<int> literals) {
        at_most_one(vector<int>(literals));
    }

    template<template<class...> class Container = initializer_list, class... Args>
    void at_most_one(const Container<pair<int, bool>, Args...>& literals) {
        vector<int> ids;
        ids.reserve(literals.size());
        for (auto [i, value] : literals) ids.push_back(literal(i, value));
        at_most_one(ids);
    }

    void add_if(int u, int v) {
        imply(u, v, negate(v), negate(u));
    }

    void add_or(int u, int v) {
        imply(negate(u), v, negate(v), u);
    }

    void add_clause(int i, bool f, int j, bool g) {
        add_or(literal(i, f), literal(j, g));
    }

    void fix(int i, bool value) {
        add_clause(i, value, i, value);
    }

private:
    void imply(int u, int v, int a, int b) {
        if (u == v) return;
        assert(scc.edges.size() <= size_t(numeric_limits<int>::max() - (a == u ? 1 : 2)));
        scc.edges.emplace_back(u, v);
        if (a != u) scc.edges.emplace_back(a, b);
    }

    vector<int> assignment() const {
        if (n && scc[0] == scc[n]) return {};
        vector<int> res(n);
        for (int i = 0; i < n; ++i) {
            if (scc[i] == scc[n + i]) return {};
            res[i] = scc[i] > scc[n + i];
        }
        for (int i = 2 * n; i < scc.n; i += 2) {
            if (scc[i] == scc[i + 1]) return {};
        }
        return res;
    }

    int literal(int i, bool value) const {
        assert(0 <= i && i < n);
        return value ? i : negate(i);
    }
};

#endif

/**
 * @brief 2-SAT
 */
