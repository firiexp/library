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
    vector<char> forbidden;
    vector<tuple<int, int, Wide>> edges;
    vector<tuple<int, int, Cost>> differences;
    vector<tuple<int, int, int>> limits;
    Wide base = 0;

    int states(int v) const {
        return start[v + 1] - start[v] + 1;
    }

    int threshold(int v, long long a) const {
        if (a <= 0) return source;
        if (a >= states(v)) return sink;
        return start[v] + (int(a) - 1);
    }

    size_t label_id(int v, int a) const {
        return size_t(start[v] - 2) + v + a;
    }

    template<class F>
    void for_each_edge(F emit) const {
        for (int i = 2; i < start.back(); ++i) {
            assert(unary[i] > numeric_limits<Wide>::min());
            if (unary[i] > 0) emit(i, sink, unary[i]);
            if (unary[i] < 0) emit(source, i, -unary[i]);
        }
        for (int v = 0; v + 1 < int(start.size()); ++v) {
            for (int a = 2; a < states(v); ++a) {
                int x = threshold(v, a);
                emit(x, x - 1, hard);
            }
            for (int a = 0; a < states(v); ++a) {
                if (forbidden[label_id(v, a)]) emit(threshold(v, a), threshold(v, a + 1), hard);
            }
        }
        for (auto [from, to, capacity] : edges) emit(from, to, capacity);
        for (auto [u, v, weight] : differences) {
            for (int a = 1; a < max(states(u), states(v)); ++a) {
                int x = threshold(u, a), y = threshold(v, a);
                if (x != sink) emit(x, y, weight);
                if (y != sink) emit(y, x, weight);
            }
        }
        for (auto [u, v, offset] : limits) {
            for (long long a = max(0LL, 1LL + offset); a < states(u); ++a) {
                int x = threshold(u, a), y = threshold(v, a - offset);
                if (x != y && y != source) emit(x, y, hard);
                if (y == sink) break;
            }
        }
    }

public:
    struct Result {
        Cost cost;
        vector<int> labels;
    };

private:
    optional<Result> independent() const {
        vector<int> labels(start.size() - 1, -1);
        Wide sum = 0;
        for (int v = 0; v < int(labels.size()); ++v) {
            Wide cost = 0, best = 0;
            for (int a = 0; a < states(v); ++a) {
                if (a) cost += unary[threshold(v, a)];
                if (forbidden[label_id(v, a)]) continue;
                if (labels[v] == -1 || cost < best) {
                    best = cost;
                    labels[v] = a;
                }
            }
            if (labels[v] == -1) return nullopt;
            sum += best;
        }
        return Result{static_cast<Cost>(base + sum), std::move(labels)};
    }

    template<class T>
    optional<Result> solve_flow(const vector<int>& degree, T capacity, Wide offset) const {
        Dinic<T, true> flow(start.back());
        for (int v = 0; v < start.back(); ++v) flow.G[v].reserve(degree[v]);
        for_each_edge([&](int from, int to, Wide weight) {
            flow.add_edge(from, to, weight == hard ? capacity : static_cast<T>(weight));
        });
        T cut = flow.flow(source, sink, capacity);
        if (cut == capacity) return nullopt;
        Wide optimum = base + (offset + cut);
        auto side = flow.min_cut(source);
        vector<int> labels(start.size() - 1);
        for (int v = 0; v < int(labels.size()); ++v)
            labels[v] = count(side.begin() + start[v], side.begin() + start[v + 1], true);
        return Result{static_cast<Cost>(optimum), std::move(labels)};
    }

public:
    explicit MultiProjectSelection(const vector<int>& counts) : start(counts.size() + 1, 2) {
        assert(counts.size() < size_t(numeric_limits<int>::max()));
        for (int v = 0; v < int(counts.size()); ++v) {
            assert(counts[v] > 0);
            assert(counts[v] - 1 <= numeric_limits<int>::max() - start[v]);
            start[v + 1] = start[v] + (counts[v] - 1);
        }
        unary.assign(start.back(), 0);
        forbidden.assign(counts.size() + (start.back() - 2), false);
    }

    void add_unary_cost(int v, const vector<Cost>& cost) {
        assert(cost.size() == size_t(states(v)));
        base += cost[0];
        for (int a = 1; a < states(v); ++a)
            unary[threshold(v, a)] += Wide(cost[a]) - cost[a - 1];
    }

    void add_pair_cost(int u, int v, const vector<vector<Cost>>& cost) {
        assert(cost.size() == size_t(states(u)));
        add_unary_cost(v, cost[0]);
        for (int a = 1; a < states(u); ++a) {
            assert(cost[a].size() == size_t(states(v)));
            Wide prev = Wide(cost[a][0]) - cost[a - 1][0];
            for (int b = 1; b < states(v); ++b) {
                Wide diff = Wide(cost[a][b]) - cost[a - 1][b];
                assert(prev >= diff);
                int x = threshold(u, a), y = threshold(v, b);
                if (x != y && prev > diff) edges.emplace_back(x, y, prev - diff);
                prev = diff;
            }
            unary[threshold(u, a)] += prev;
        }
    }

    void add_abs_diff(int u, int v, Cost weight = 1) {
        assert(weight >= 0);
        if (weight && u != v && max(states(u), states(v)) > 1) differences.emplace_back(u, v, weight);
    }

    void add_leq(int u, int v, int offset = 0) {
        if (offset < states(u) - 1 && (u != v || offset < 0)) limits.emplace_back(u, v, offset);
    }

    void forbid(int v, int a) {
        assert(0 <= a && a < states(v));
        forbidden[label_id(v, a)] = true;
    }

    optional<Result> solve() const {
        if (edges.empty() && differences.empty() && limits.empty()) return independent();
        Wide capacity = 1, offset = 0;
        vector<int> degree(start.back());
        for_each_edge([&](int from, int to, Wide weight) {
            assert(degree[from] < numeric_limits<int>::max() && degree[to] < numeric_limits<int>::max());
            ++degree[from];
            ++degree[to];
            if (weight != hard) {
                assert(weight >= 0 && weight <= numeric_limits<Wide>::max() - capacity);
                capacity += weight;
            }
        });
        for (Wide cost : unary) if (cost < 0) offset += cost;
        if (capacity <= numeric_limits<int>::max()) return solve_flow(degree, int(capacity), offset);
        if (capacity <= numeric_limits<long long>::max())
            return solve_flow(degree, static_cast<long long>(capacity), offset);
        return solve_flow(degree, capacity, offset);
    }
};

#endif

/**
 * @brief 多値変数のProject Selection Problem
 */
