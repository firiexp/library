#ifndef FIRIEXP_LIBRARY_DP_DIGIT_DP_CPP
#define FIRIEXP_LIBRARY_DP_DIGIT_DP_CPP

#include "../string/internal/dfa_table.cpp"

namespace digit_dp_detail {

template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T*) { return 0; }

template<bool Sum>
struct Plan {
    struct Node { int state, depth; };
    vector<int> id, active;
    vector<Node> nodes;
    vector<size_t> beg;
    vector<array<int, Sum ? 2 : 1>> edges;

    bool build(const DFA<10>& a, int root, size_t len) {
        if (len < 24 && a.next.size() < 256) return false;
        id.assign(a.next.size(), -1);
        auto visit = [&](int v, int depth) {
            if (id[v] == -1) {
                id[v] = (int)nodes.size();
                nodes.push_back({v, depth});
                beg.push_back(0);
            }
            return id[v];
        };
        visit(root, 0);
        int limit = 0;
        while (limit < (int)nodes.size() && size_t(nodes[limit].depth) < len) {
            if (nodes.size() > 16384) return false;
            auto [v, depth] = nodes[limit++];
            for (int w : a.next[v]) if (w != -1) ++beg[visit(w, depth + 1)];
        }
        beg.push_back(0);
        partial_sum(beg.begin(), beg.end(), beg.begin());
        edges.resize(beg.back());
        for (int j = 0; j < limit; ++j) {
            const auto &row = a.next[nodes[j].state];
            for (int d = 0; d < 10; ++d) {
                if (row[d] == -1) continue;
                size_t k = --beg[id[row[d]]];
                edges[k][0] = j;
                if constexpr (Sum) edges[k][1] = d;
            }
        }
        vector<char> live(nodes.size());
        for (int v = 0; v < (int)nodes.size(); ++v) if (a.accept[nodes[v].state]) {
            live[v] = 1;
            active.push_back(v);
        }
        for (size_t j = 0; j < active.size() && active.size() < nodes.size(); ++j) {
            int v = active[j];
            for (size_t k = beg[v]; k < beg[v + 1]; ++k) {
                int u = edges[k][0];
                if (live[u]) continue;
                live[u] = 1;
                active.push_back(u);
            }
        }
        active.clear();
        for (int v = 0; v < (int)nodes.size(); ++v) {
            if (live[v]) active.push_back(v);
            else id[nodes[v].state] = -1;
        }
        return true;
    }
};

template<class T, bool Sum, unsigned Mod>
inline auto run(const string& lower, const string& upper, const DFA<10>& a) {
    using A = conditional_t<Mod != 0, unsigned long long, T>;
    struct Counts { A count = A(0); };
    struct Sums { A count = A(0), sum = A(0); };
    using Cell = conditional_t<Sum, Sums, Counts>;
    auto reduce = [](A x) {
        if constexpr (Mod) return x % Mod;
        else return x;
    };
    auto result = [&](A count, A sum) {
        if constexpr (Sum) return pair<T, T>{T(reduce(count)), T(reduce(sum))};
        else return T(reduce(count));
    };
    auto zero = result(A(0), A(0));
    assert(!lower.empty() && !upper.empty());
    if (a.initial == -1 || none_of(a.accept.begin(), a.accept.end(), [](char x) { return x; })) return zero;
    string_view l(lower), r(upper);
    while (l.size() > 1 && l.front() == '0') l.remove_prefix(1);
    while (r.size() > 1 && r.front() == '0') r.remove_prefix(1);
    if (l.size() > r.size() || (l.size() == r.size() && l > r)) return zero;
    int s = (int)a.next.size();
    assert(a.next.size() == a.accept.size() && 0 <= a.initial && a.initial < s);
    auto start = a.next[a.initial];
    start[0] = s;
    auto next = [&](int v) -> const auto& { return v == s ? start : a.next[v]; };
    auto accepted = [&](int v) {
        if (v == s) v = a.next[a.initial][0];
        return v != -1 && a.accept[v];
    };
    size_t i = 0, pad = r.size() - l.size();
    auto low = [&](size_t k) { return k < pad ? 0 : l[k - pad] - '0'; };
    auto advance = [&](int &v, int d, A &prefix) {
        v = next(v)[d];
        if constexpr (Sum) {
            if (v != -1) prefix = reduce(prefix * A(10) + A(d));
        }
    };
    int left = s;
    A lo(0);
    for (; i < r.size() && low(i) == r[i] - '0'; ++i) {
        advance(left, low(i), lo);
        if (left == -1) return zero;
    }
    if (i == r.size()) return accepted(left) ? result(A(1), lo) : zero;
    int right = left;
    A hi = lo;
    Plan<Sum> plan;
    auto &order = plan.active;
    bool gather = Mod && plan.build(a, left == s ? a.initial : left, r.size() - i);
    if (gather && order.empty()) return zero;
    int n = gather ? int(plan.nodes.size()) : s;
    bool full = !Mod && !Sum && r.size() - i > 20;
    if (full) for (const auto &row : a.next) if (find(row.begin(), row.end(), -1) != row.end()) {
        full = false;
        break;
    }
    vector<Cell> dp(n), buf(n);
    auto split = [&](int v, int from, int to, A prefix) {
        const auto &row = next(v);
        for (int d = from; d < to; ++d) {
            int w = row[d];
            assert(w != s);
            if (gather && w != -1) w = plan.id[w];
            if (w == -1) continue;
            dp[w].count += A(1);
            if constexpr (Sum) dp[w].sum += prefix * A(10) + A(d);
        }
    };
    split(left, low(i) + 1, r[i] - '0', lo);
    advance(left, low(i), lo);
    advance(right, r[i] - '0', hi);
    size_t active = 0, first = i;
    for (++i; i < r.size(); ++i) {
        if (!gather) {
            fill(buf.begin(), buf.end(), Cell{});
            for (int v = 0; v < s; ++v) {
                Cell x = dp[v];
                x.count = reduce(x.count);
                if constexpr (Sum) {
                    x.sum = reduce(x.sum);
                    if (x.count == A(0) && x.sum == A(0)) continue;
                    for (int d = 0; d < 10; ++d) {
                        int w = a.next[v][d];
                        if (w == -1) continue;
                        buf[w].count += x.count;
                        buf[w].sum += x.sum * A(10) + x.count * A(d);
                    }
                } else if (full) {
                    for (int w : a.next[v]) buf[w].count += x.count;
                } else if (!(x.count == A(0))) {
                    for (int w : a.next[v]) if (w != -1) buf[w].count += x.count;
                }
            }
        } else {
            while (active < order.size() && size_t(plan.nodes[order[active]].depth) <= i - first + 1) ++active;
            for (size_t j = 0; j < active; ++j) {
                int v = order[j];
                Cell dst;
                for (size_t k = plan.beg[v]; k < plan.beg[v + 1]; ++k) {
                    const auto &x = dp[plan.edges[k][0]];
                    dst.count += x.count;
                    if constexpr (Sum) dst.sum += x.sum * A(10) + x.count * A(plan.edges[k][1]);
                }
                buf[v].count = reduce(dst.count);
                if constexpr (Sum) buf[v].sum = reduce(dst.sum);
            }
        }
        dp.swap(buf);
        if (left != -1) {
            int x = low(i);
            split(left, x + 1, 10, lo);
            advance(left, x, lo);
        }
        if (right != -1) {
            int y = r[i] - '0';
            split(right, 0, y, hi);
            advance(right, y, hi);
        }
    }
    A count(0), sum(0);
    for (int v = 0; v < n; ++v) if (a.accept[gather ? plan.nodes[v].state : v]) {
        count += reduce(dp[v].count);
        if constexpr (Sum) sum += reduce(dp[v].sum);
    }
    auto include = [&](int v, const A &prefix) {
        if (!accepted(v)) return;
        count += A(1);
        if constexpr (Sum) sum += prefix;
    };
    include(left, lo);
    include(right, hi);
    return result(count, sum);
}

template<class T, bool Sum>
inline auto solve(const string& l, const string& r, const DFA<10>& a) {
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T*>(nullptr));
    if constexpr (mod) {
        constexpr auto limit = ~0ULL / mod / (Sum ? 190 : 10) - 100;
        if (a.next.size() <= limit) return run<T, Sum, mod>(l, r, a);
    }
    return run<T, Sum, 0>(l, r, a);
}

}

template<class T>
inline T digit_count(const string& lower, const string& upper, const DFA<10>& a) {
    return digit_dp_detail::solve<T, false>(lower, upper, a);
}

template<class T>
inline pair<T, T> digit_count_sum(const string& lower, const string& upper, const DFA<10>& a) {
    return digit_dp_detail::solve<T, true>(lower, upper, a);
}

#endif

/**
 * @brief 上下限付き桁DPの個数と総和
 */
