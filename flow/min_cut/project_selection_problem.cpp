#ifndef FIRIEXP_LIBRARY_FLOW_MIN_CUT_PROJECT_SELECTION_PROBLEM_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_CUT_PROJECT_SELECTION_PROBLEM_CPP

#include "../max_flow/dinic.cpp"

template<class T>
class ProjectSelectionProblem {
    int n;
    T base_score{};
    vector<T> weight;
    vector<tuple<int, int, T>> penalty;
    vector<char> forced_true, forced_false;
    vector<int> selected;

    void add_all_profit(const vector<int> &vs, T profit, bool all_true) {
        assert(profit >= 0);
        if (profit == 0) return;
        if (vs.empty()) {
            base_score += profit;
            return;
        }
        int bonus_vertex = vs.front();
        const auto count = vs.size();
        if (count > 1) {
            bonus_vertex = add_vertex();
            for (size_t i = 0; i < count; ++i) {
                if (all_true) add_if_then(bonus_vertex, vs[i]);
                else add_if_then(vs[i], bonus_vertex);
            }
        }
        if (all_true) add_true_profit(bonus_vertex, profit);
        else add_false_profit(bonus_vertex, profit);
    }

public:
    ProjectSelectionProblem() : n(0) {}
    explicit ProjectSelectionProblem(int n)
        : n(n), base_score(0), weight(n, 0), forced_true(n, false), forced_false(n, false) {}

    int add_vertex() {
        weight.emplace_back(0);
        forced_true.emplace_back(false);
        forced_false.emplace_back(false);
        return n++;
    }

    int size() const {
        return n;
    }

    void add_true_profit(int v, T x) {
        weight[v] += x;
    }

    void add_false_profit(int v, T x) {
        base_score += x;
        weight[v] -= x;
    }

    void add_all_true_profit(const vector<int> &vs, T profit) {
        add_all_profit(vs, profit, true);
    }

    void add_all_false_profit(const vector<int> &vs, T profit) {
        add_all_profit(vs, profit, false);
    }

    void add_penalty(int x, int y, T cost) {
        penalty.emplace_back(x, y, cost);
    }

    void add_pair_profit(int u, int v, T p00, T p01, T p10, T p11) {
        assert(p00 + p11 >= p01 + p10);
        T cost = p00 + p11 - p01 - p10;
        base_score += p00;
        add_true_profit(u, p11 - p01);
        add_true_profit(v, p01 - p00);
        add_penalty(u, v, cost);
    }

    void add_if_then(int x, int y) {
        add_penalty(x, y, INF<T>);
    }

    void force_true(int v) {
        forced_true[v] = true;
    }

    void force_false(int v) {
        forced_false[v] = true;
    }

    T solve() {
        int s = n, t = n + 1;
        Dinic<T, true> mf(n + 2);
        T offset = base_score;
        for (int v = 0; v < n; ++v) {
            if (weight[v] >= 0) {
                offset += weight[v];
                mf.add_edge(s, v, weight[v]);
            } else {
                mf.add_edge(v, t, -weight[v]);
            }
            if (forced_true[v]) mf.add_edge(s, v, INF<T>);
            if (forced_false[v]) mf.add_edge(v, t, INF<T>);
        }
        for (auto&& [x, y, cost] : penalty) {
            mf.add_edge(x, y, cost);
        }
        T cut = mf.flow(s, t);

        if (cut == INF<T>) {
            selected.clear();
            return -INF<T>;
        }
        auto vis = mf.min_cut(s);
        selected.resize(n);
        for (int v = 0; v < n; ++v) {
            selected[v] = vis[v];
        }
        return offset - cut;
    }

    const vector<int>& get_selected() const {
        return selected;
    }
};

#endif

/**
 * @brief Project Selection Problem
 */
