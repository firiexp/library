template<typename F, typename C>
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

    explicit PrimalDual(int n) : G(n), potential(n), min_cost(n), prevv(n), preve(n) {}

    int add_edge(int u, int v, F cap, C cost){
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

    struct P{
        C first; int second;
        P(C first,int second):first(first),second(second){}
        bool operator<(const P&a) const{return a.first<first;}
    };
    void dijkstra(int s, int t = -1){
        if (need_potential) initialize_potential();
        priority_queue<P> Q;
        fill(min_cost.begin(),min_cost.end(), INF<C>);
        fill(prevv.begin(), prevv.end(), -1);
        prevv[s] = s;
        min_cost[s] = 0;
        Q.emplace(0, s);
        while(!Q.empty()){
            P p = Q.top(); Q.pop();
            int v = p.second;
            if(min_cost[v] < p.first) continue;
            if(v == t) break;
            for(int i = 0; i < (int)G[v].size(); ++i){
                edge &e=G[v][i];
                if(e.cap==0) continue;
                C next = min_cost[v] + e.cost + potential[v] - potential[e.to];
                if (prevv[e.to] == -1 || next < min_cost[e.to]) {
                    min_cost[e.to] = next;
                    prevv[e.to] = v;
                    preve[e.to] = i;
                    Q.emplace(min_cost[e.to], e.to);
                }
            }
        }
    }

    pair<F, C> flow(int s, int t, F limit = INF<F>) {
        return run_flow(s, t, limit, [](F, C, C) {});
    }

    vector<pair<F, C>> slope(int s, int t, F limit = INF<F>) {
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
        while(amount < limit){
            dijkstra(s, t);
            if (prevv[t] == -1) break;
            for (int i = 0; i < (int)potential.size(); ++i) {
                potential[i] += prevv[i] == -1 ? min_cost[t] : min(min_cost[i], min_cost[t]);
            }

            F d = limit - amount;
            for(int v = t; v != s; v = prevv[v]){
                d = min(d, G[prevv[v]][preve[v]].cap);
            }
            amount += d;
            C marginal = potential[t] - potential[s];
            using ProductFlow = conditional_t<is_unsigned_v<F>, __int128_t, F>;
            res += marginal * static_cast<ProductFlow>(d);
            for(int v = t; v != s; v = prevv[v]){
                G[prevv[v]][preve[v]].cap -= d;
                G[v][G[prevv[v]][preve[v]].rev].cap += d;
            }
            output(amount, res, marginal);
        }
        return {amount, res};
    }
};

/**
 * @brief 最小費用流(Primal-Dual)
 */
