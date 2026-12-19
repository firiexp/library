#ifndef FIRIEXP_LIBRARY_FLOW_MIN_CUT_MULTI_PROJECT_SELECTION_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_CUT_MULTI_PROJECT_SELECTION_CPP

#include "../max_flow/dinic.cpp"

template<class Cost = long long>
class MultiProjectSelection {
    static_assert(numeric_limits<Cost>::is_integer && numeric_limits<Cost>::is_signed
                  && sizeof(Cost) <= sizeof(__int128_t));
    using Wide = __int128_t;
    static constexpr int source = 0, sink = 1;
    static constexpr Wide hard = -1;

    vector<int> start;
    vector<Wide> unary;
    vector<tuple<int, int, Wide>> edges;
    Wide base = 0;

    int states(int v) const {
        return start[v + 1] - start[v] + 1;
    }

    int threshold(int v, long long a) const {
        if (a <= 0) return source;
        if (a >= states(v)) return sink;
        return start[v] + (int(a) - 1);
    }

    void add_edge(int from, int to, Wide capacity) {
        if (from != to && from != sink && to != source && capacity != 0)
            edges.emplace_back(from, to, capacity);
    }

public:
    struct Result {
        Cost cost;
        vector<int> labels;
    };

    explicit MultiProjectSelection(const vector<int>& counts) : start(counts.size() + 1, 2) {
        for (int v = 0; v < int(counts.size()); ++v) {
            assert(counts[v] > 0);
            start[v + 1] = start[v] + (counts[v] - 1);
            for (int a = 2; a < counts[v]; ++a)
                add_edge(threshold(v, a), threshold(v, a - 1), hard);
        }
        unary.resize(start.back());
    }

    void add_unary_cost(int v, const vector<Cost>& cost) {
        assert(int(cost.size()) == states(v));
        base += cost[0];
        for (int a = 1; a < states(v); ++a)
            unary[threshold(v, a)] += Wide(cost[a]) - cost[a - 1];
    }

    void add_pair_cost(int u, int v, const vector<vector<Cost>>& cost) {
        assert(int(cost.size()) == states(u));
        add_unary_cost(v, cost[0]);
        for (int a = 1; a < states(u); ++a) {
            assert(int(cost[a].size()) == states(v));
            Wide prev = Wide(cost[a][0]) - cost[a - 1][0];
            for (int b = 1; b < states(v); ++b) {
                Wide diff = Wide(cost[a][b]) - cost[a - 1][b];
                assert(prev >= diff);
                add_edge(threshold(u, a), threshold(v, b), prev - diff);
                prev = diff;
            }
            unary[threshold(u, a)] += prev;
        }
    }

    void add_abs_diff(int u, int v, Cost weight = 1) {
        assert(weight >= 0);
        for (int a = 1; a < max(states(u), states(v)); ++a) {
            int x = threshold(u, a), y = threshold(v, a);
            add_edge(x, y, weight);
            add_edge(y, x, weight);
        }
    }

    void add_leq(int u, int v, int offset = 0) {
        for (int a = 0; a < states(u); ++a) {
            int target = threshold(v, static_cast<long long>(a) - offset);
            add_edge(threshold(u, a), target, hard);
            if (target == sink) break;
        }
    }

    void forbid(int v, int a) {
        assert(0 <= a && a < states(v));
        add_edge(threshold(v, a), threshold(v, a + 1), hard);
    }

    optional<Result> solve() const {
        Dinic<Wide, true> flow(start.back());
        Wide unary_offset = 0, hard_capacity = 1;
        for (int i = 2; i < start.back(); ++i) {
            if (unary[i] > 0) {
                flow.add_edge(i, sink, unary[i]);
                hard_capacity += unary[i];
            } else if (unary[i] < 0) {
                hard_capacity -= unary[i];
                flow.add_edge(source, i, -unary[i]);
                unary_offset += unary[i];
            }
        }
        for (auto [from, to, capacity] : edges)
            if (capacity != hard) hard_capacity += capacity;
        for (auto [from, to, capacity] : edges)
            flow.add_edge(from, to, capacity == hard ? hard_capacity : capacity);

        Wide cut = flow.flow(source, sink, hard_capacity);
        if (cut == hard_capacity) return nullopt;
        Wide optimum = base + (cut + unary_offset);
        auto side = flow.min_cut(source);
        vector<int> labels(start.size() - 1);
        for (int v = 0; v < int(labels.size()); ++v)
            labels[v] = count(side.begin() + start[v], side.begin() + start[v + 1], true);
        return Result{static_cast<Cost>(optimum), move(labels)};
    }
};

#endif

/**
 * @brief 多値変数のProject Selection Problem
 */
