#ifndef FIRIEXP_LIBRARY_FLOW_DINIC_CPP
#define FIRIEXP_LIBRARY_FLOW_DINIC_CPP

template<class T, bool directed>
class Dinic {
    static_assert(directed || numeric_limits<T>::is_signed,
                  "undirected flow requires a signed capacity type");
    struct input_edge {
        int from, index;
        T capacity;
    };
    vector<input_edge> positions;
    vector<int> bfs_queue;

    template<class Usable>
    void bfs(int s, int t, Usable usable){
        fill(level.begin(),level.end(), -1);
        bfs_queue.clear();
        level[s] = 0;
        bfs_queue.push_back(s);
        for(size_t head = 0; head < bfs_queue.size(); ++head){
            int v = bfs_queue[head];
            for (auto &&e : G[v]){
                if(usable(e.cap) && level[e.to] < 0){
                    level[e.to] = level[v] + 1;
                    if(e.to == t) return;
                    bfs_queue.push_back(e.to);
                }
            }
        }
    }
 
    T dfs(int v, int t, T f){
        if(v == t) return f;
        T pushed = 0;
        for(int &i = iter[v]; i < int(G[v].size()); ++i){
            edge &e = G[v][i];
            if(e.cap > 0 && level[v] + 1 == level[e.to]){
                T d = dfs(e.to, t, min<T>(f - pushed, e.cap));
                if(d == 0) continue;
                e.cap -= d;
                G[e.to][e.rev].cap += d;
                pushed += d;
                if(pushed >= f) break;
            }
        }
        return pushed;
    }

    T dfs_scaling(int v, int t, T threshold, T f){
        if(v == t) return f;
        T res = 0;
        for(int &i = iter[v]; i < int(G[v].size()); i++){
            edge &e = G[v][i];
            if(e.cap >= threshold && level[v] < level[e.to]){
                T d = dfs_scaling(e.to, t, threshold, min<T>(f - res, e.cap));
                if(d == 0) continue;
                e.cap -= d;
                G[e.to][e.rev].cap += d;
                res += d;
                if(f - res < threshold) break;
            }
        }
        return res;
    }
public:
    struct Edge {
        int from, to;
        T capacity, flow;
    };

    struct edge {
        T cap;
        int to{}, rev{};
        edge() = default;
        edge(int to, T cap, int rev) : cap(cap), to(to), rev(rev) {}
    };
 
    vector<vector<edge>> G;
    vector<int> level, iter;
    Dinic() = default;
    explicit Dinic(int n) : G(n), level(n), iter(n) {}
 
    int add_edge(int from, int to, T cap){
        int from_id = G[from].size(), to_id = G[to].size();
        int id = positions.size();
        positions.push_back({from, from_id, cap});
        if(from == to) ++to_id;
        G[from].emplace_back(to, cap, to_id);
        G[to].emplace_back(from, directed ? 0 : cap, from_id);
        return id;
    }

    Edge get_edge(int id) const {
        const auto &p = positions[id];
        const auto &e = G[p.from][p.index];
        return {p.from, e.to, p.capacity, T(p.capacity - e.cap)};
    }

    void change_edge(int id, T capacity, T flow) {
        auto &p = positions[id];
        auto &e = G[p.from][p.index];
        p.capacity = capacity;
        e.cap = capacity - flow;
        G[e.to][e.rev].cap = directed ? flow : capacity + flow;
    }

    void reset_flow() {
        for(int id = 0; id < int(positions.size()); ++id)
            change_edge(id, positions[id].capacity, 0);
    }

    vector<Edge> edges() const {
        vector<Edge> result;
        result.reserve(positions.size());
        for(int id = 0; id < int(positions.size()); ++id)
            result.push_back(get_edge(id));
        return result;
    }

    vector<char> min_cut(int s) const {
        vector<char> reachable(G.size(), false);
        queue<int> q;
        reachable[s] = true;
        q.emplace(s);
        while(!q.empty()) {
            int v = q.front(); q.pop();
            for(const auto &e : G[v]) {
                if(e.cap <= 0 || reachable[e.to]) continue;
                reachable[e.to] = true;
                q.emplace(e.to);
            }
        }
        return reachable;
    }

    T flow(int s, int t, T lim = INF<T>){
        T ret = 0;
        while(lim > 0) {
            bfs(s, t, [](const T &cap) { return cap > 0; });
            if(level[t] < 0) break;
            fill(iter.begin(),iter.end(), 0);
            while(lim > 0){
                T f = dfs(s, t, lim);
                if(f == 0) break;
                ret += f;
                lim -= f;
            }
        }
        return ret;
    }

    template<class U = T, enable_if_t<is_same_v<U, T> && numeric_limits<U>::is_integer, int> = 0>
    T flow_scaling(int s, int t, T lim = INF<T>){
        if(lim == 0) return 0;
        T upper = 0;
        for(const auto &adj : G)
            for(const auto &e : adj) upper = max(upper, e.cap);
        upper = min(upper, lim);
        if(upper == 0) return 0;
        T ret = 0;
        T threshold = 1;
        while(threshold <= upper / 2) threshold <<= 1;
        while(threshold && ret < lim) {
            bfs(s, t, [threshold](const T &cap) { return cap >= threshold; });
            if(level[t] < 0){
                threshold >>= 1;
                continue;
            }
            fill(iter.begin(),iter.end(), 0);
            ret += dfs_scaling(s, t, threshold, lim - ret);
        }
        return ret;
    }
};

#endif

/**
 * @brief Dinic法(Dinic)
 */
