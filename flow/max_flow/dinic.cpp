#ifndef FIRIEXP_LIBRARY_FLOW_MAX_FLOW_DINIC_CPP
#define FIRIEXP_LIBRARY_FLOW_MAX_FLOW_DINIC_CPP

template<class T = long long, bool directed = true>
class Dinic {
    static_assert(directed || numeric_limits<T>::is_signed,
                  "undirected flow requires a signed capacity type");
    static auto residual(T x) {
        if constexpr (directed || !numeric_limits<T>::is_integer) return x;
        else if constexpr (is_same_v<T, __int128>) return static_cast<unsigned __int128>(x);
        else return make_unsigned_t<T>(x);
    }
    using Residual = decltype(residual(T(0)));

    struct input_edge {
        int from, index;
        T capacity;
    };
    vector<input_edge> positions;
    vector<int> bfs_queue;

    template<bool Scaling = false, class Usable>
    void bfs(int s, int t, Usable usable){
        fill(level.begin(),level.end(), -1);
        bfs_queue.clear();
        level[s] = 0;
        bfs_queue.push_back(s);
        for(size_t head = 0; head < bfs_queue.size(); ++head){
            int v = bfs_queue[head];
            for (auto &&e : G[v]){
                if constexpr (Scaling) {
                    if (!usable(e.cap * Residual(level[e.to] < 0))) continue;
                    level[e.to] = level[v] + 1;
                    if(e.to == t) return;
                    bfs_queue.push_back(e.to);
                } else if(usable(e.cap) && level[e.to] < 0){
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
                T d = dfs(e.to, t, min<Residual>(f - pushed, e.cap));
                if(d == 0) continue;
                e.cap -= d;
                G[e.to][e.rev].cap += d;
                pushed += d;
                if(pushed >= f) break;
            }
        }
        return pushed;
    }

    T dfs_scaling(int v, int t, Residual threshold, T f){
        if(v == t) return f;
        T res = 0;
        for(int &i = iter[v]; i < int(G[v].size()); i++){
            edge &e = G[v][i];
            if(e.cap >= threshold && level[v] < level[e.to]){
                T d = dfs_scaling(e.to, t, threshold, min<Residual>(f - res, e.cap));
                if(d == 0) continue;
                e.cap -= d;
                G[e.to][e.rev].cap += d;
                res += d;
                if(residual(f - res) < threshold) break;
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
        Residual cap;
        int to{}, rev{};
        edge() = default;
        edge(int to, T cap, int rev) : cap(cap), to(to), rev(rev) {}
    };
 
    vector<vector<edge>> G;
    vector<int> level, iter;
    Dinic() = default;
    explicit Dinic(int n) : G(n), level(n), iter(n) {
        assert(n >= 0);
    }
 
    int add_edge(int from, int to, T cap){
        assert(0 <= from && from < int(G.size()) && 0 <= to && to < int(G.size()));
        assert(cap >= 0);
        int from_id = G[from].size(), to_id = G[to].size();
        int id = positions.size();
        positions.push_back({from, from_id, cap});
        if(from == to) ++to_id;
        G[from].emplace_back(to, cap, to_id);
        G[to].emplace_back(from, directed ? 0 : cap, from_id);
        return id;
    }

    Edge get_edge(int id) const {
        assert(0 <= id && id < int(positions.size()));
        const auto &p = positions[id];
        const auto &e = G[p.from][p.index];
        Residual cap = p.capacity;
        T flow = e.cap > cap ? -T(e.cap - cap) : T(cap - e.cap);
        return {p.from, e.to, p.capacity, flow};
    }

    void change_edge(int id, T capacity, T flow) {
        assert(0 <= id && id < int(positions.size()) && capacity >= 0);
        if constexpr (directed) assert(0 <= flow && flow <= capacity);
        else assert(-capacity <= flow && flow <= capacity);
        auto &p = positions[id];
        auto &e = G[p.from][p.index];
        p.capacity = capacity;
        auto &reverse = G[e.to][e.rev];
        if constexpr (directed) {
            e.cap = capacity - flow;
            reverse.cap = flow;
        } else {
            T amount = flow < 0 ? -flow : flow;
            e.cap = capacity - amount;
            reverse.cap = residual(capacity) + amount;
            if (flow < 0) swap(e.cap, reverse.cap);
        }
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
        assert(0 <= s && s < int(G.size()));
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

    vector<int> min_cut_sides(int s, int t) const {
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()));
        auto reachable = min_cut(s);
        if (reachable[t]) return {};
        vector<int> side(G.size(), 2);
        for (int v = 0; v < int(G.size()); ++v)
            if (reachable[v]) side[v] = 0;
        queue<int> q;
        side[t] = 1;
        q.push(t);
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (const auto &e : G[v]) {
                if (side[e.to] != 2 || G[e.to][e.rev].cap <= 0) continue;
                side[e.to] = 1;
                q.push(e.to);
            }
        }
        return side;
    }

    T flow(int s, int t, T lim = INF<T>){
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()));
        T ret = 0;
        while(lim > 0) {
            bfs(s, t, [](const Residual &cap) { return cap > 0; });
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
        assert(0 <= s && s < int(G.size()) && 0 <= t && t < int(G.size()));
        if(lim <= 0) return 0;
        Residual upper = 0;
        for (const auto &e : G[s]) upper = max(upper, e.cap);
        upper = min(upper, residual(lim));
        if(upper == 0) return 0;
        T ret = 0;
        Residual threshold = 1;
        while(threshold <= upper / 2) threshold <<= 1;
        while (threshold && ret < lim) {
            Residual next = 0;
            bfs<true>(s, t, [&](Residual cap) {
                if (cap >= threshold) return true;
                next |= cap;
                return false;
            });
            if (level[t] < 0) {
                while (threshold > next) threshold >>= 1;
                if (threshold && G[t].size() <= bfs_queue.size()) {
                    Residual incoming = 0;
                    for (const auto &e : G[t]) {
                        incoming |= G[e.to][e.rev].cap;
                        if (incoming >= threshold) break;
                    }
                    while (threshold > incoming) threshold >>= 1;
                }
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
