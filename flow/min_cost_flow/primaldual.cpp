#ifndef FIRIEXP_LIBRARY_FLOW_MIN_COST_FLOW_PRIMALDUAL_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_COST_FLOW_PRIMALDUAL_CPP

template<typename F = long long, typename C = long long>
struct PrimalDual {
    struct Edge {
        int from, to;
        F capacity;
        C cost;
        F flow;
    };

    struct edge {
        F cap;
        C cost;
        int to, rev;
        edge() = default;
        edge(int to, F cap, C cost, int rev) : cap(cap), cost(cost), to(to), rev(rev) {}
    };
    vector<vector<edge>> G;
    vector<C> potential, min_cost;
    vector<int> prevv, preve;

    explicit PrimalDual(int n) : G(checked_size(n)), potential(n), min_cost(n), prevv(n), preve(n) {}

    int add_edge(int u, int v, F cap, C cost) {
        assert(0 <= u && u < int(G.size()) && 0 <= v && v < int(G.size()) && cap >= 0);
        if constexpr (integral_cost) assert(cost != numeric_limits<C>::lowest());
        need_potential |= cap > 0 && (cost < 0 || potential[u] < potential[v]);
        int from_id = G[u].size(), to_id = G[v].size();
        int id = positions.size();
        positions.push_back({u, from_id, cap});
        if (u == v) ++to_id;
        G[u].emplace_back(v, cap, cost, to_id);
        G[v].emplace_back(u, 0, narrow(Work(0) - cost), from_id);
        return id;
    }

    Edge get_edge(int id) const {
        assert(0 <= id && id < int(positions.size()));
        const auto& p = positions[id];
        const auto& e = G[p.from][p.index];
        return {p.from, e.to, p.capacity, e.cost, F(p.capacity - e.cap)};
    }

    vector<Edge> edges() const {
        vector<Edge> result;
        result.reserve(positions.size());
        for (int id = 0; id < int(positions.size()); ++id)
            result.push_back(get_edge(id));
        return result;
    }

    void dijkstra(int s, int t = -1) {
        assert(0 <= s && s < int(G.size()) && (t == -1 || (0 <= t && t < int(G.size()))));
        prepare(s);
        Queue queue(G.size());
        shortest_path<false>(s, t, queue, nullptr);
        publish_distances();
    }

    pair<F, C> flow(int s, int t, F limit = INF<F>) {
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()) && s != t && limit >= 0);
        return run_flow(s, t, limit, [](F, C, C) {});
    }

    vector<pair<F, C>> slope(int s, int t, F limit = INF<F>) {
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()) && s != t && limit >= 0);
        vector<pair<F, C>> result{{0, 0}};
        C previous = 0;
        run_flow(s, t, limit, [&](F amount, C cost, C marginal) {
            if (result.size() > 1 && marginal == previous) result.pop_back();
            result.emplace_back(amount, cost);
            previous = marginal;
        });
        return result;
    }

private:
    static constexpr bool word_cost = numeric_limits<C>::is_bounded && numeric_limits<C>::is_integer &&
                                      numeric_limits<C>::is_signed && numeric_limits<C>::digits <= 63;
#if defined(__SIZEOF_INT128__)
    using Wide = conditional_t<is_same_v<C, __int128_t>, __uint128_t, C>;
#else
    using Wide = C;
#endif
    using Work = conditional_t<word_cost, unsigned long long, Wide>;
    static constexpr bool integral_cost = !is_same_v<Work, C>;

    vector<Work> dist;

    static int checked_size(int n) {
        assert(n >= 0);
        return n;
    }

    static C narrow(Work x) {
        if constexpr (integral_cost) {
            constexpr Work high = numeric_limits<C>::max(), mask = 2 * high + 1;
            x &= mask;
            if (x > high) return C(-1 - C(mask - x));
        }
        return C(x);
    }

    static C accumulate_cost(C result, C cost, F amount) {
        if constexpr (integral_cost && numeric_limits<F>::is_integer) {
            return narrow(Work(result) + Work(cost) * Work(amount));
        } else {
            return result + cost * amount;
        }
    }

    struct ActiveEdges {
        int count = 0, index = 0;

        void change(int i, int delta) {
            count += delta;
            index ^= i;
        }
    };

    struct Candidate {
        Work distance;
        int vertex;
        Candidate(Work distance, int vertex) : distance(distance), vertex(vertex) {}
        bool operator<(const Candidate& rhs) const { return rhs.distance < distance; }
    };

    struct Heap : priority_queue<Candidate> {
        explicit Heap(size_t) {}
        void remove(int) {}
        void clear() { this->c.clear(); }
        void add(int v, const vector<Work>& dist, bool) { this->emplace(dist[v], v); }
        int pop(const vector<Work>& dist) {
            while (!this->empty()) {
                auto p = this->top();
                priority_queue<Candidate>::pop();
                if (dist[p.vertex] == p.distance) return p.vertex;
            }
            return -1;
        }
    };

    struct Radix {
        static constexpr int bits = numeric_limits<unsigned long long>::digits;
        int head[bits + 1];
        struct Link {
            int prev, next, bin;
        };
        vector<Link> links;
        Work last;

        explicit Radix(size_t n) : links(n) {}

        void clear() {
            last = 0;
            fill(head, head + bits + 1, -1);
        }

        void remove(int v) {
            auto [p, q, b] = links[v];
            if (p < 0) head[b] = q;
            else links[p].next = q;
            if (q >= 0) links[q].prev = p;
        }

        void add(int v, const vector<Work>& dist, bool first) {
            Work x = dist[v] ^ last;
#if defined(__GNUC__) || defined(__clang__)
            int i = x ? bits - __builtin_clzll(x) : 0;
#else
            int i = 0;
            for (; x; x >>= 1) ++i;
#endif
            if (!first) {
                if (links[v].bin == i) return;
                remove(v);
            }
            int u = head[i];
            links[v] = {-1, u, i};
            if (u >= 0) links[u].prev = v;
            head[i] = v;
        }

        int pop(const vector<Work>& dist) {
            if (head[0] < 0) {
                int i = 1;
                while (i <= bits && head[i] < 0) ++i;
                if (i > bits) return -1;
                last = dist[head[i]];
                for (int v = links[head[i]].next; v >= 0; v = links[v].next) last = min(last, dist[v]);
                int v = head[i];
                head[i] = -1;
                while (v >= 0) {
                    int u = links[v].next;
                    add(v, dist, true);
                    v = u;
                }
            }
            int v = head[0];
            remove(v);
            return v;
        }
    };

    using Queue = conditional_t<word_cost, Radix, Heap>;

    template<bool reverse, bool dense = false>
    void shortest_path(int s, int t, Queue& pending, const ActiveEdges* active) {
        fill(prevv.begin(), prevv.end(), -1);
        dist.resize(G.size());
        prevv[s] = s;
        dist[s] = 0;
        pending.clear();
        int v = s;
        for (;;) {
            Work base = dist[v];
            if constexpr (reverse) base -= potential[v];
            else base += potential[v];
            C bound = 0;
            if constexpr (integral_cost) {
                constexpr C hi = numeric_limits<C>::max(), lo = numeric_limits<C>::lowest();
                C absolute = narrow(reverse ? Work(0) - base : base);
                if constexpr (reverse) bound = absolute < 0 ? C(lo - absolute) : lo;
                else bound = absolute > 0 ? C(hi - absolute) : hi;
            }
            int l = 0, r = G[v].size();
            if (dense && active[v].count <= 1) {
                l = active[v].index;
                r = l + active[v].count;
            }
            int ready = -1;
            for (int i = l; i < r; ++i) {
                const auto& e = G[v][i];
                int u = e.to;
                Work next;
                if constexpr (reverse) {
                    if (G[u][e.rev].cap == 0) continue;
                    if (integral_cost && e.cost < bound) continue;
                    next = base - e.cost + potential[u];
                } else {
                    if (e.cap == 0) continue;
                    if (integral_cost && e.cost > bound) continue;
                    next = base + e.cost - potential[u];
                }
                if constexpr (is_floating_point_v<C>) next = max(next, dist[v]);
                bool first = prevv[u] < 0;
                if (!first && next >= dist[u]) continue;
                dist[u] = next;
                prevv[u] = v;
                preve[u] = i;
                if (u == t) {
                    if (next == dist[v]) return;
                    continue;
                }
                if (next == dist[v] && (!dense || first) &&
                    (ready < 0 || (dense && active[u].count == 1 && G[u][active[u].index].to == t))) {
                    if (ready >= 0) pending.add(ready, dist, true);
                    if (!first) pending.remove(u);
                    ready = u;
                } else {
                    pending.add(u, dist, first);
                }
            }
            v = ready < 0 ? pending.pop(dist) : ready;
            if (v < 0 || (t >= 0 && prevv[t] >= 0 && dist[t] <= dist[v])) return;
        }
    }

    bool need_potential = false;
    struct input_edge {
        int from, index;
        F capacity;
    };
    vector<input_edge> positions;

    void publish_distances() {
        for (int v = 0; v < int(G.size()); ++v)
            min_cost[v] = prevv[v] < 0 ? INF<C> : narrow(dist[v]);
    }

    void prepare(int s) {
        if (need_potential || potential[s] > 0) initialize_potential();
    }

    void initialize_potential() {
        int n = G.size();
        fill(potential.begin(), potential.end(), C(0));
        vector<int> indegree(n), order;
        for (const auto& adj : G)
            for (const auto& e : adj)
                if (e.cap > 0) ++indegree[e.to];
        for (int v = 0; v < n; ++v)
            if (indegree[v] == 0) order.push_back(v);

        auto relax = [&](int v, const edge& e) {
            if constexpr (integral_cost)
                assert(e.cost >= 0 || potential[v] >= numeric_limits<C>::lowest() - e.cost);
            C next = narrow(Work(potential[v]) + e.cost);
            if (next >= potential[e.to]) return false;
            potential[e.to] = next;
            return true;
        };
        for (int i = 0; i < int(order.size()); ++i) {
            int v = order[i];
            for (const auto& e : G[v]) {
                if (e.cap == 0) continue;
                relax(v, e);
                if (--indegree[e.to] == 0) order.push_back(e.to);
            }
        }
        order.clear();
        for (int v = 0; v < n; ++v)
            if (indegree[v] > 0) order.push_back(v);
        for (int pass = 1; pass < int(order.size()); ++pass) {
            bool changed = false;
            for (int v : order)
                for (const auto& e : G[v])
                    if (e.cap > 0 && relax(v, e)) changed = true;
            if (!changed) break;
        }
        need_potential = false;
    }

    void toward_sink(int t, Queue& queue) {
        shortest_path<true>(t, -1, queue, nullptr);
        Work cap = 0;
        for (int v = 0; v < int(G.size()); ++v)
            if (prevv[v] >= 0) cap = max(cap, dist[v]);
        if constexpr (integral_cost) {
            for (C x : potential) cap = min(cap, Work(x) - numeric_limits<C>::lowest());
        }
        for (int v = 0; v < int(G.size()); ++v) {
            Work delta = prevv[v] < 0 ? cap : min(cap, dist[v]);
            potential[v] = narrow(Work(potential[v]) - delta);
        }
    }

    void adjust(int t) {
        if (!dist[t]) return;
        auto decrease = [&](int v) -> Work {
            return prevv[v] < 0 || dist[v] >= dist[t] ? Work(0) : dist[t] - dist[v];
        };
        Work shift = 0;
        if constexpr (integral_cost) {
            for (int i = 0; i < int(G.size()); ++i) {
                Work delta = decrease(i);
                Work room = Work(potential[i]) - numeric_limits<C>::lowest();
                if (room < delta) shift = max(shift, delta - room);
            }
        }
        for (int i = 0; i < int(G.size()); ++i) {
            Work delta = decrease(i);
            if constexpr (integral_cost) {
                if (shift > delta && shift - delta > Work(numeric_limits<C>::max()) - potential[i]) {
                    initialize_potential();
                    return;
                }
            }
            potential[i] = narrow(Work(potential[i]) - delta + shift);
        }
    }

    template<class Output>
    pair<F, C> run_flow(int s, int t, F limit, Output output) {
        prepare(s);
        Queue queue(G.size());
        vector<ActiveEdges> active;
        if (limit > 1 && positions.size() / G.size() >= 4) {
            toward_sink(t, queue);
            active.resize(G.size());
            for (int v = 0; v < int(G.size()); ++v)
                for (int i = 0; i < int(G[v].size()); ++i)
                    if (G[v][i].cap > 0) active[v].change(i, 1);
        }
        F amount = 0;
        C res = 0;
        while (amount < limit) {
            if (active.empty()) shortest_path<false>(s, t, queue, nullptr);
            else shortest_path<false, true>(s, t, queue, active.data());
            if (prevv[t] == -1) break;

            F d = limit - amount;
            for (int v = t; v != s; v = prevv[v]) {
                d = min(d, G[prevv[v]][preve[v]].cap);
            }
            amount += d;
            C marginal = narrow(dist[t] + potential[t] - potential[s]);
            res = accumulate_cost(res, marginal, d);
            for (int v = t; v != s; v = prevv[v]) {
                int u = prevv[v], i = preve[v];
                auto& e = G[u][i];
                auto& rev = G[v][e.rev];
                e.cap -= d;
                if (!active.empty()) {
                    if (e.cap == 0) active[u].change(i, -1);
                    if (rev.cap == 0) active[v].change(e.rev, 1);
                }
                rev.cap += d;
            }
            adjust(t);
            output(amount, res, marginal);
        }
        if (limit > 0) publish_distances();
        return {amount, res};
    }
};

#endif

/**
 * @brief 最小費用流(Primal-Dual)
 */
