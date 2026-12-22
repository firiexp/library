#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_TWOSAT_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_TWOSAT_CPP

#include "offline_reachability.cpp"

struct TwoSAT {
    struct SCC {
        using CSR = scc_detail::CSR;

        int n = 0;
        vector<pair<int, int>> edges;
        vector<int> cmp;
        SCC() = default;
        explicit SCC(int n) : n(n) {}

        void add_edge(int a, int b){
            edges.emplace_back(a, b);
        }

        int build() {
            vector<int> active, used;
            return scc_detail::decompose(CSR(n, edges), active, used, cmp);
        }

        int operator[](int k) const { return cmp[k]; }
    };

    int n;
    SCC scc;
    explicit TwoSAT(int n) : n(n), scc(n*2) {};
    int negate(int v) const {
        if (v >= 2 * n) return v ^ 1;
        return v < n ? v + n : v - n;
    }

    vector<int> build() {
        scc.build();
        vector<int> res(n);
        for (int i = 0; i < n; ++i) {
            if(scc[i] == scc[n+i]) return {};
            res[i] = scc[i] > scc[n+i];
        }
        for (int i = 2 * n; i < scc.n; i += 2) {
            if (scc[i] == scc[i + 1]) return {};
        }
        return res;
    }

    optional<vector<int>> classify() {
        auto result = build();
        if ((int)result.size() != n) return nullopt;
        vector<pair<int, int>> queries;
        queries.reserve(2 * n);
        for (int i = 0; i < n; ++i) {
            queries.emplace_back(i, negate(i));
            queries.emplace_back(negate(i), i);
        }
        auto reachable = offline_reachability(scc.n, scc.edges, queries);
        for (int i = 0; i < n; ++i) {
            if (!reachable[2 * i] && !reachable[2 * i + 1]) result[i] = -1;
        }
        return result;
    }

    void at_most_one(const vector<int>& literals) {
        int k = literals.size();
        if (k < 2) return;
        if (k == 2) {
            add_if(literals[0], negate(literals[1]));
            return;
        }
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

    void add_if(int u, int v){ // u -> v
        scc.add_edge(u, v);
        scc.add_edge(negate(v), negate(u));
    }

    void add_or(int u, int v){ // u || v
        add_if(negate(u), v);
    }

    void add_clause(int i, bool f, int j, bool g) {
        add_or(literal(i, f), literal(j, g));
    }

    void fix(int i, bool value) {
        add_clause(i, value, i, value);
    }

private:
    int literal(int i, bool value) const {
        assert(0 <= i && i < n);
        return value ? i : negate(i);
    }
};

#endif

/**
 * @brief 2-SAT
 */
