#ifndef FIRIEXP_LIBRARY_FLOW_MIN_CUT_PROJECT_SELECTION_PROBLEM_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_CUT_PROJECT_SELECTION_PROBLEM_CPP

template<class T = long long>
class ProjectSelectionProblem {
    static_assert(numeric_limits<T>::is_integer && numeric_limits<T>::is_signed,
                  "ProjectSelectionProblem requires a signed integer type");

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
        assert(cost >= 0);
        if (x != y && cost > 0) penalty.emplace_back(x, y, cost);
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
        selected.clear();
        vector<T> balance(weight);
        T offset = base_score, cut = 0;
        for (int v = 0; v < n; ++v) {
            if (forced_true[v] && forced_false[v]) return -INF<T>;
            T& x = balance[v];
            if (x > 0) offset += x;
            x = min(INF<T>, max<T>(-INF<T>, x));
            if (forced_true[v] || forced_false[v]) {
                T lost = forced_true[v] ? max<T>(0, -x) : max(T(0), x);
                if (lost >= INF<T> - cut) return -INF<T>;
                cut += lost;
                x = forced_true[v] ? INF<T> - lost : lost - INF<T>;
            }
        }
        if (penalty.empty()) {
            selected.resize(n);
            for (int v = 0; v < n; ++v) selected[v] = balance[v] > 0;
            return offset - cut;
        }

        vector<int> start(n + 1), degree(n);
        for (const auto& [u, v, cost] : penalty) {
            ++start[u + 1];
            ++start[v + 1];
        }
        for (int v = 0; v < n; ++v) start[v + 1] += start[v];
        vector<Edge> edge(start[n]);
        for (const auto& [u, v, cost] : penalty) {
            int a = start[u] + degree[u]++, b = start[v] + degree[v]++;
            edge[a] = {cost, v, b};
            edge[b] = {0, u, a};
        }
        vector<Step> order;
        if (!reduce(start, degree, edge, order, balance, cut)) return -INF<T>;

        vector<int> solution(n);
        bool core = false;
        for (int v = 0; v < n; ++v) {
            solution[v] = balance[v] > 0;
            if (degree[v] <= 0) continue;
            core = true;
            if (degree[v] == start[v + 1] - start[v]) continue;
            int pos = start[v];
            for (int i = start[v]; i < start[v + 1]; ++i) {
                if (edge[i].to < 0) continue;
                edge[pos] = edge[i];
                edge[edge[pos].rev].rev = pos;
                ++pos;
            }
        }
        if (core && !solve_core(balance, start, degree, edge, solution, cut)) return -INF<T>;
        for (size_t i = order.size(); i > 0; --i) {
            auto [v, a, b, mask] = order[i - 1];
            if (mask >= 0) solution[v] = (mask >> (2 * solution[a] + solution[b])) & 1;
        }
        selected = std::move(solution);
        return offset - cut;
    }

private:
    struct Edge {
        T cap;
        int to, rev;
    };

    struct Step {
        int v, left = 0, right = 0, mask = -1;
    };

    bool reduce(const vector<int>& start, vector<int>& degree, vector<Edge>& edge,
                vector<Step>& order, vector<T>& balance, T& cut) const {
        for (int v = 0; v < n; ++v) {
            if (0 < degree[v] && degree[v] <= 2) order.push_back({v});
        }
        for (size_t h = 0; h < order.size(); ++h) {
            int v = order[h].v;
            if (degree[v] <= 0) continue;
            Edge a{0, -1, -1}, b{0, -1, -1};
            for (int i = start[v]; i < start[v + 1]; ++i) {
                auto [cap, u, rev] = edge[i];
                if (u < 0) continue;
                if (cap > 0) b = edge[i];
                else a = {edge[rev].cap, u, rev};
            }
            if (degree[v] == 2 && (a.to < 0 || b.to < 0)) continue;
            T x = balance[v];
            T delta = min(b.cap, max<T>(-a.cap, x));
            if (delta) {
                int u = delta > 0 ? b.to : a.to;
                T y = balance[u];
                T lost = delta > 0 ? min(delta, max<T>(0, -y)) : min<T>(-delta, max(T(0), y));
                if (lost >= INF<T> - cut) return false;
                cut += lost;
                if (delta > 0) balance[u] = min<T>(y, INF<T> - delta) + delta;
                else balance[u] = max<T>(y, -INF<T> - delta) + delta;
            }
            T left = a.cap + min(T(0), delta), right = b.cap - max(T(0), delta);
            int mask = 0b1000 | ((left > right) << 2) | ((x > 0) << 1);
            if (x > b.cap) mask = 0b1111;
            if (x <= -a.cap) mask = 0;
            order[h] = {v, a.to < 0 ? b.to : a.to, b.to < 0 ? a.to : b.to, mask};
            degree[v] = -1;
            T capacity = min(left, right);
            if (a.to != b.to && capacity > 0) {
                edge[a.rev] = {capacity, b.to, b.rev};
                edge[b.rev] = {0, a.to, a.rev};
            } else {
                for (auto e : {a, b}) {
                    if (e.to < 0) continue;
                    edge[e.rev].to = -1;
                    int d = --degree[e.to];
                    if (d == 2 || d == 1) order.push_back({e.to});
                }
            }
        }
        return true;
    }

    bool solve_core(vector<T>& balance, const vector<int>& start, const vector<int>& degree,
                    vector<Edge>& edge, vector<int>& solution, T& cut) const {
        vector<int> level(n, -1), next(n), queue;
        for (int v = 0; v < n; ++v) {
            if (degree[v] <= 0 || balance[v] <= 0) continue;
            T threshold = balance[v] / degree[v];
            if (threshold < 1) threshold = 1;
            for (;;) {
                for (int i = start[v]; i < start[v] + degree[v] && balance[v] > 0; ++i) {
                    Edge& e = edge[i];
                    int u = e.to;
                    if (e.cap < threshold || balance[u] >= 0) continue;
                    T sent = min(e.cap, min<T>(balance[v], -balance[u]));
                    if (sent >= INF<T> - cut) return false;
                    cut += sent;
                    balance[v] -= sent;
                    balance[u] += sent;
                    e.cap -= sent;
                    edge[e.rev].cap += sent;
                }
                if (threshold == 1 || !balance[v]) break;
                threshold = 1;
            }
            solution[v] = balance[v] > 0;
            if (solution[v]) queue.push_back(v);
        }
        struct Frame {
            T remaining;
            int vertex;
        };
        vector<Frame> stack;
        auto augment = [&](int root, int depth) {
            int v = root;
            T remaining = balance[root];
            for (;;) {
                if (remaining) {
                    int& i = next[v];
                    int end = start[v] + degree[v];
                    int target = level[v] + 1;
                    if (target == depth) {
                        for (; i < end; ++i) {
                            Edge& e = edge[i];
                            int u = e.to;
                            if (e.cap <= 0 || balance[u] >= 0) continue;
                            T sent = min(remaining, min<T>(e.cap, -balance[u]));
                            balance[u] += sent;
                            e.cap -= sent;
                            edge[e.rev].cap += sent;
                            remaining -= sent;
                            if (!remaining) break;
                        }
                    } else {
                        while (i < end && (level[edge[i].to] != target || edge[i].cap <= 0)) ++i;
                        if (i < end) {
                            stack.push_back({remaining, v});
                            remaining = min(remaining, edge[i].cap);
                            v = edge[i].to;
                            continue;
                        }
                    }
                }
                if (remaining) level[v] = -1;
                if (stack.empty()) return balance[root] - remaining;
                auto frame = stack.back();
                stack.pop_back();
                v = frame.vertex;
                Edge& e = edge[next[v]];
                T sent = min(e.cap, frame.remaining) - remaining;
                e.cap -= sent;
                edge[e.rev].cap += sent;
                remaining = frame.remaining - sent;
                if (remaining) ++next[v];
            }
        };
        while (!queue.empty()) {
            int roots = queue.size(), depth = -1;
            for (int v : queue) level[v] = 0;
            for (int h = 0; h < (int)queue.size() && depth == -1; ++h) {
                int v = queue[h];
                for (int i = start[v]; i < start[v] + degree[v]; ++i) {
                    int u = edge[i].to;
                    if (level[u] != -1 || edge[i].cap <= 0) continue;
                    if (balance[u] < 0) {
                        depth = level[v] + 1;
                        break;
                    }
                    level[u] = level[v] + 1;
                    queue.push_back(u);
                }
            }
            if (depth == -1) {
                for (int v : queue) solution[v] = 1;
                break;
            }
            for (int v : queue) next[v] = start[v];
            for (int r = 0; r < roots; ++r) {
                int v = queue[r];
                T sent = augment(v, depth);
                if (sent >= INF<T> - cut) return false;
                cut += sent;
                balance[v] -= sent;
                solution[v] = balance[v] > 0;
            }
            for (int v : queue) level[v] = -1;
            int active = 0;
            for (int r = 0; r < roots; ++r) {
                if (solution[queue[r]]) queue[active++] = queue[r];
            }
            queue.resize(active);
        }
        return true;
    }

public:
    const vector<int>& get_selected() const {
        return selected;
    }
};

#endif

/**
 * @brief Project Selection Problem
 */
