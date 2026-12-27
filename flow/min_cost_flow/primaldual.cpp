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
        F cap; C cost; int to, rev;
        edge() = default;
        edge(int to, F cap, C cost, int rev):cap(cap), cost(cost), to(to), rev(rev) {};
    };
    vector<vector<edge>> G;
    vector<C> potential, min_cost;
    vector<int> prevv, preve;

    explicit PrimalDual(int n) : G(n), potential(n), min_cost(n), prevv(n), preve(n) {
        assert(n >= 0);
    }

    int add_edge(int u, int v, F cap, C cost){
        assert(0 <= u && u < int(G.size()) && 0 <= v && v < int(G.size()) && cap >= 0);
        has_negative_cost |= cap > 0 && cost < 0;
        need_potential = has_negative_cost;
        int from_id = G[u].size(), to_id = G[v].size();
        int id = positions.size();
        positions.push_back({u, from_id, cap});
        if(u == v) ++to_id;
        G[u].emplace_back(v, cap, cost, to_id);
        G[v].emplace_back(u, 0, -cost, from_id);
        return id;
    }

    Edge get_edge(int id) const {
        assert(0 <= id && id < int(positions.size()));
        const auto &p = positions[id];
        const auto &e = G[p.from][p.index];
        return {p.from, e.to, p.capacity, e.cost, F(p.capacity - e.cap)};
    }

    vector<Edge> edges() const {
        vector<Edge> result;
        result.reserve(positions.size());
        for(int id = 0; id < int(positions.size()); ++id)
            result.push_back(get_edge(id));
        return result;
    }

    void dijkstra(int s, int t = -1) {
        assert(0 <= s && s < int(G.size()) && (t == -1 || (0 <= t && t < int(G.size()))));
        if (need_potential) initialize_potential();
        DistanceQueue queue;
        shortest_path<false>(s, t, queue, nullptr);
    }

    pair<F, C> flow(int s, int t, F limit = INF<F>) {
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()) && limit >= 0);
        return run_flow(s, t, limit, [](F, C, C) {});
    }

    vector<pair<F, C>> slope(int s, int t, F limit = INF<F>) {
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()) && limit >= 0);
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
    struct ActiveEdges {
        int count = 0, index = 0;

        void change(int i, int delta) {
            count += delta;
            index ^= i;
        }
    };

    struct Candidate {
        C distance;
        int vertex;
        Candidate(C distance, int vertex) : distance(distance), vertex(vertex) {}
        bool operator<(const Candidate& rhs) const { return rhs.distance < distance; }
    };

    struct DistanceQueue : priority_queue<Candidate> {
        void clear() { this->c.clear(); }

        void compact(const vector<C>& distance) {
            auto& heap = this->c;
            heap.erase(remove_if(heap.begin(), heap.end(), [&](const Candidate& p) {
                return distance[p.vertex] < p.distance;
            }), heap.end());
            make_heap(heap.begin(), heap.end());
        }
    };

    template<bool dense>
    void shortest_path(int s, int t, DistanceQueue& queue, const ActiveEdges* active) {
        queue.clear();
        fill(min_cost.begin(), min_cost.end(), INF<C>);
        fill(prevv.begin(), prevv.end(), -1);
        prevv[s] = s;
        min_cost[s] = 0;
        int ready = s;
        while (ready != -1 || !queue.empty()) {
            int v = ready;
            if (v != -1) {
                ready = -1;
            } else {
                auto p = queue.top();
                if (t >= 0 && prevv[t] != -1 && p.distance >= min_cost[t]) break;
                queue.pop();
                v = p.vertex;
                if (min_cost[v] < p.distance) continue;
            }
            C distance = min_cost[v];
            int l = 0, r = G[v].size();
            if constexpr (dense) {
                if (!active[v].count) continue;
                if (active[v].count == 1) {
                    l = active[v].index;
                    r = l + 1;
                }
            }
            for (int i = l; i < r; ++i) {
                const auto& e = G[v][i];
                if (e.cap == 0) continue;
                C next = distance + e.cost + potential[v] - potential[e.to];
                if (prevv[e.to] == -1 || next < min_cost[e.to]) {
                    min_cost[e.to] = next;
                    prevv[e.to] = v;
                    preve[e.to] = i;
                    if (e.to == t) {
                        if (next == distance) return;
                    } else if (!dense && ready == -1 && next == distance) {
                        ready = e.to;
                    } else {
                        queue.emplace(next, e.to);
                    }
                }
            }
            if (dense && queue.size() >= 8 * G.size()) queue.compact(min_cost);
        }
    }

    bool has_negative_cost = false, need_potential = false;
    struct input_edge {
        int from, index;
        F capacity;
    };
    vector<input_edge> positions;

    void initialize_potential() {
        int n = G.size();
        vector<int> indegree(n), order;
        for (const auto &adj : G)
            for (const auto &e : adj)
                if (e.cap > 0) ++indegree[e.to];
        for (int v = 0; v < n; ++v)
            if (indegree[v] == 0) order.push_back(v);

        auto relax = [&](int v, const edge &e) {
            C next = potential[v] + e.cost;
            if (next >= potential[e.to]) return false;
            potential[e.to] = next;
            return true;
        };
        for (int i = 0; i < int(order.size()); ++i) {
            int v = order[i];
            for (const auto &e : G[v]) {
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
                for (const auto &e : G[v])
                    if (e.cap > 0 && relax(v, e)) changed = true;
            if (!changed) break;
        }
        need_potential = false;
    }

    template<class Output>
    pair<F, C> run_flow(int s, int t, F limit, Output output) {
        F amount = 0;
        C res = 0;
        if (need_potential) initialize_potential();
        DistanceQueue queue;
        vector<ActiveEdges> active;
        if (positions.size() >= 4 * G.size() && limit > 1) {
            active.resize(G.size());
            for (int v = 0; v < int(G.size()); ++v)
                for (int i = 0; i < int(G[v].size()); ++i)
                    if (G[v][i].cap > 0) active[v].change(i, 1);
        }
        while (amount < limit) {
            if (active.empty()) shortest_path<false>(s, t, queue, nullptr);
            else shortest_path<true>(s, t, queue, active.data());
            if (prevv[t] == -1) break;
            for (int i = 0; i < (int)potential.size(); ++i) {
                potential[i] += prevv[i] == -1 ? min_cost[t] : min(min_cost[i], min_cost[t]);
            }

            F d = limit - amount;
            for (int v = t; v != s; v = prevv[v]) {
                d = min(d, G[prevv[v]][preve[v]].cap);
            }
            amount += d;
            C marginal = potential[t] - potential[s];
            using ProductFlow = conditional_t<is_unsigned_v<F>, __int128_t, F>;
            res += marginal * static_cast<ProductFlow>(d);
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
            output(amount, res, marginal);
        }
        return {amount, res};
    }
};

#endif

/**
 * @brief 最小費用流(Primal-Dual)
 */
