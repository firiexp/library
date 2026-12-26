#ifndef FIRIEXP_LIBRARY_FLOW_MAX_FLOW_MAXFLOW_LOWER_BOUND_CPP
#define FIRIEXP_LIBRARY_FLOW_MAX_FLOW_MAXFLOW_LOWER_BOUND_CPP

#include "dinic.cpp"

template<class T = long long>
class MaxFlowLowerBound {
    static_assert(numeric_limits<T>::is_integer && numeric_limits<T>::is_signed,
                  "MaxFlowLowerBound requires a signed integer capacity type");

    struct raw_edge {
        int from{}, to{};
        T lower{}, upper{};
    };

    enum class Goal { maximum, minimum, circulation };

public:
    struct Result {
        bool exists;
        T value;
        vector<T> edge_flow;
    };

    int n = 0;
    vector<raw_edge> edges;
    MaxFlowLowerBound() = default;
    explicit MaxFlowLowerBound(int n) : n(n) {}

    void add_edge(int from, int to, T lower, T upper) {
        edges.push_back({from, to, lower, upper});
    }

    pair<bool, T> max_flow(int s, int t) const {
        auto result = max_flow_with_edges(s, t);
        return {result.exists, result.value};
    }

    pair<bool, T> min_flow(int s, int t) const {
        auto result = min_flow_with_edges(s, t);
        return {result.exists, result.value};
    }

    Result max_flow_with_edges(int s, int t) const {
        return solve(Goal::maximum, s, t);
    }

    Result min_flow_with_edges(int s, int t) const {
        return solve(Goal::minimum, s, t);
    }

    Result circulation() const {
        return solve(Goal::circulation);
    }

private:
    Result solve(Goal goal, int s = -1, int t = -1) const {
        int ss = n, tt = n + 1;
        Dinic<T, true> mf(n + 2);
        vector<T> b(n, 0);
        for(auto &&e : edges) {
            mf.add_edge(e.from, e.to, e.upper - e.lower);
            b[e.from] -= e.lower;
            b[e.to] += e.lower;
        }

        T req = 0;
        for(int v = 0; v < n; ++v) {
            if(b[v] > 0) {
                req += b[v];
                mf.add_edge(ss, v, b[v]);
            } else if(b[v] < 0) {
                mf.add_edge(v, tt, -b[v]);
            }
        }

        int ts = goal == Goal::circulation ? -1 : mf.add_edge(t, s, INF<T>);
        if(mf.flow(ss, tt, req) != req) return {false, 0, {}};

        T value = 0;
        if(ts >= 0) {
            T base = mf.get_edge(ts).flow;
            for(int id = edges.size(); id <= ts; ++id) mf.change_edge(id, 0, 0);
            value = goal == Goal::minimum ? base - mf.flow(t, s, base) : base + mf.flow(s, t);
        }
        Result result{true, value, {}};
        result.edge_flow.reserve(edges.size());
        for(size_t i = 0; i < edges.size(); ++i) {
            result.edge_flow.push_back(edges[i].lower + mf.get_edge(i).flow);
        }
        return result;
    }
};

#endif

/**
 * @brief 下限制約付きフロー
 */
