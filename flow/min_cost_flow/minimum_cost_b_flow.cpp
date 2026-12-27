#ifndef FIRIEXP_LIBRARY_FLOW_MIN_COST_FLOW_MINIMUM_COST_B_FLOW_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_COST_FLOW_MINIMUM_COST_B_FLOW_CPP

template<class Flow = long long, class Cost = long long>
struct MinimumCostBFlow {
    static_assert(is_integral_v<Flow> && is_signed_v<Flow> && sizeof(Flow) <= 8);
    static_assert(is_integral_v<Cost> && is_signed_v<Cost> && sizeof(Cost) <= 8);
    using Sum = __int128_t;
    using Balance = Sum;
    using Distance = Sum;
    using Capacity = make_unsigned_t<Flow>;

    struct Edge {
        int from, to;
        Flow lower, cap, flow;
        Cost cost;

        Capacity residual_cap() const {
            return Capacity(Sum(cap) - flow);
        }
    };

    int n;

private:
    struct Arc {
        int to;
        unsigned rev : numeric_limits<int>::digits;
        unsigned backward : 1;
        Capacity cap;
        Cost shifted_cost;
        int order, pos;

        Distance cost() const {
            return Distance(shifted_cost) + backward;
        }
    };

    struct EdgeRef {
        int from, idx;
        Flow upper;
    };

    struct Range {
        int eligible = 0, positive = 0;
    };

    vector<Range> range;
    vector<vector<Arc>> g;
    vector<Balance> b;
    vector<EdgeRef> edges;
    vector<Distance> potential;
    bool potential_valid = false;
    Capacity max_width = 0;

    Arc& rev_edge(const Arc& e) {
        return g[e.to][e.rev];
    }

    void move_arc(int v, int i, int j) {
        auto& es = g[v];
        int k = es[i].pos;
        if (j == k) return;
        es[es[j].order].pos = k;
        es[i].pos = j;
        swap(es[k].order, es[j].order);
    }

public:
    explicit MinimumCostBFlow(int n) : n(n), range(n), g(n), b(n), potential(n) {}

    void add_supply(int v, Flow x) {
        potential_valid = false;
        b[v] += x;
    }

    void add_demand(int v, Flow x) {
        potential_valid = false;
        b[v] -= x;
    }

    int add_edge(int from, int to, Flow lower, Flow upper, Cost cost) {
        assert(lower <= upper);
        potential_valid = false;
        Flow flow = clamp(Flow(0), lower, upper);
        b[from] -= flow;
        b[to] += flow;
        int idx = g[from].size(), rev = int(g[to].size()) + (from == to);
        g[from].push_back({to, unsigned(rev), 0, Capacity(Balance(upper) - flow), cost, idx, idx});
        g[to].push_back({from, unsigned(idx), 1, Capacity(Balance(flow) - lower), Cost(-1 - Distance(cost)), rev, rev});
        if (upper > flow) move_arc(from, idx, range[from].positive++);
        if (lower < flow) move_arc(to, rev, range[to].positive++);
        max_width = max(max_width, Capacity(Balance(upper) - lower));
        edges.push_back({from, idx, upper});
        return (int)edges.size() - 1;
    }

    Edge get_edge(int i) const {
        auto [u, idx, upper] = edges[i];
        auto& e = g[u][idx];
        Flow flow = Balance(upper) - e.cap;
        Flow lower = Balance(flow) - g[e.to][e.rev].cap;
        return {u, e.to, lower, upper, flow, Cost(e.cost())};
    }

    vector<Flow> get_flows() const {
        vector<Flow> ret;
        ret.reserve(edges.size());
        for (auto [u, idx, upper] : edges) ret.push_back(Balance(upper) - g[u][idx].cap);
        return ret;
    }

    vector<Distance> get_potential() const {
        if (potential_valid) return potential;
        vector<Distance> ret(n);
        for (int iter = 0; iter < n; ++iter) {
            bool updated = false;
            for (int v = 0; v < n; ++v) {
                for (auto& e : g[v]) {
                    if (e.cap && ret[e.to] > ret[v] + e.cost()) {
                        ret[e.to] = ret[v] + e.cost();
                        updated = true;
                    }
                }
            }
            if (!updated) break;
        }
        return ret;
    }

    pair<bool, Sum> solve() {
        for (auto& r : range) r.eligible = 0;
        constexpr Distance unreachable = Distance(~__uint128_t(0) >> 1);
        vector<Distance> dist;
        vector<int> parent, excess, deficit, rank, ready, child, cursor;
        vector<Capacity> limit;
        vector<pair<Distance, int>> heap;

        auto push = [&](int v, int i, Capacity amount, Capacity delta) {
            auto& e = g[v][i];
            e.cap -= amount;
            if (e.cap < delta) {
                move_arc(v, i, --range[v].eligible);
                if (e.cap == 0) move_arc(v, i, --range[v].positive);
            }
            int w = e.to;
            auto& rev = rev_edge(e);
            if (rev.cap == 0) move_arc(w, e.rev, range[w].positive++);
            if (rev.cap < delta) move_arc(w, e.rev, range[w].eligible++);
            rev.cap += amount;
        };

        vector<pair<int, int>> negative_edges;
        auto saturate_negative = [&](Capacity delta) {
            Capacity pending = 0;
            excess.clear();
            deficit.clear();
            negative_edges.clear();
            for (int v = 0; v < n; ++v) {
                for (int j = range[v].eligible; j < range[v].positive; ++j) {
                    int i = g[v][j].order;
                    auto& e = g[v][i];
                    if (e.cap < delta) {
                        pending = max(pending, e.cap);
                        continue;
                    }
                    move_arc(v, i, range[v].eligible++);
                    if (e.cost() + potential[v] < potential[e.to]) negative_edges.emplace_back(v, i);
                }
            }
            for (auto [v, i] : negative_edges) {
                auto& e = g[v][i];
                b[v] -= e.cap;
                b[e.to] += e.cap;
                push(v, i, e.cap, delta);
            }
            Balance positive = 0, negative = 0;
            for (int v = 0; v < n; ++v) {
                if (b[v] >= delta) excess.push_back(v);
                else if (b[v] <= -Balance(delta)) deficit.push_back(v);
                positive = max(positive, b[v]);
                negative = min(negative, b[v]);
            }
            return max<Balance>(pending, min(positive, -negative));
        };

        auto cmp = [](const auto& a, const auto& b) { return a.first > b.first; };
        auto dual = [&](Capacity delta) {
            if (excess.empty() || deficit.empty()) return false;

            dist.assign(n, unreachable);
            rank.assign(n, n);
            parent.resize(n);
            ready.clear();
            heap.clear();
            for (int v : excess) {
                dist[v] = potential[v];
                ready.push_back(v);
                parent[v] = -1;
            }

            int reached = 0, head = 0, count = 0;
            bool seeded = false;
            Distance farthest = 0;
            while (true) {
                int v;
                if (head < (int)ready.size()) {
                    v = ready[head++];
                } else {
                    if (!seeded) {
                        for (int u = 0; u < n; ++u) {
                            if (rank[u] == n && dist[u] < unreachable) {
                                heap.emplace_back(dist[u] - potential[u], u);
                            }
                        }
                        make_heap(heap.begin(), heap.end(), cmp);
                        seeded = true;
                    }
                    if (heap.empty()) break;
                    pop_heap(heap.begin(), heap.end(), cmp);
                    auto [d, u] = heap.back();
                    heap.pop_back();
                    if (d + potential[u] != dist[u]) continue;
                    v = u;
                    farthest = d;
                }
                rank[v] = count++;
                if (b[v] <= -Balance(delta) && ++reached == (int)deficit.size()) break;
                for (int j = 0; j < range[v].eligible; ++j) {
                    auto& e = g[v][g[v][j].order];
                    Distance nd = dist[v] + e.cost();
                    if (nd >= dist[e.to]) continue;
                    dist[e.to] = nd;
                    parent[e.to] = e.rev;
                    nd -= potential[e.to];
                    if (nd == farthest) ready.push_back(e.to);
                    else if (seeded) {
                        heap.emplace_back(nd, e.to);
                        push_heap(heap.begin(), heap.end(), cmp);
                    }
                }
            }

            for (int v = 0; v < n; ++v) {
                potential[v] = min(dist[v], potential[v] + farthest);
            }
            return reached > 0;
        };

        auto predecessor = [&](int v, Capacity delta) {
            int& p = parent[v];
            if (p >= 0 && rev_edge(g[v][p]).cap >= delta && cursor[g[v][p].to] >= 0) return p;
            while (cursor[v] < (int)g[v].size()) {
                int i = cursor[v]++;
                auto& r = g[v][i];
                if (rank[r.to] >= rank[v] || cursor[r.to] < 0) continue;
                if (r.cost() + potential[v] == potential[r.to] && rev_edge(r).cap >= delta) {
                    p = i;
                    return p;
                }
            }
            return -1;
        };

        auto primal = [&](Capacity delta) {
            cursor.assign(n, 0);
            child.resize(n);
            limit.resize(n);
            for (int t : deficit) {
                if (rank[t] == n) continue;
                while (b[t] <= -Balance(delta) && cursor[t] >= 0) {
                    int v = t;
                    Capacity f = min<Balance>(-b[t], numeric_limits<Capacity>::max());
                    while (b[v] < delta) {
                        int p = predecessor(v, delta);
                        if (p < 0) {
                            cursor[v] = -1;
                            if (v == t) break;
                            v = child[v];
                            f = limit[v];
                            continue;
                        }
                        limit[v] = f;
                        f = min(f, rev_edge(g[v][p]).cap);
                        child[g[v][p].to] = v;
                        v = g[v][p].to;
                    }
                    if (v == t) break;
                    f = min<Balance>(f, b[v]);
                    b[v] -= f;
                    b[t] += f;
                    while (v != t) {
                        v = child[v];
                        auto& r = g[v][parent[v]];
                        push(r.to, r.rev, f, delta);
                    }
                }
            }
            excess.erase(remove_if(excess.begin(), excess.end(), [&](int v) {
                return b[v] < delta;
            }), excess.end());
            deficit.erase(remove_if(deficit.begin(), deficit.end(), [&](int v) {
                return b[v] > -Balance(delta);
            }), deficit.end());
        };

        Capacity delta = max_width != 0;
        while (delta && delta <= max_width / 2) delta <<= 1;
        while (delta > 0) {
            Balance bound = saturate_negative(delta);
            if (bound >= delta) {
                while (dual(delta)) primal(delta);
                delta >>= 1;
            } else {
                while (delta > bound) delta >>= 1;
            }
        }

        __uint128_t total = 0;
        bool ok = all_of(b.begin(), b.end(), [](Balance x) { return x == 0; });
        for (auto [u, idx, upper] : edges) {
            auto& e = g[u][idx];
            total += (Balance(upper) - e.cap) * e.cost();
        }
        potential_valid = ok;
        constexpr Sum sum_max = Sum(~__uint128_t(0) >> 1);
        Sum value = total <= __uint128_t(sum_max) ? Sum(total) : -1 - Sum(~total);
        return {ok, value};
    }
};

#endif

/**
 * @brief 最小費用b-flow(Min-Cost b-Flow)
 */
