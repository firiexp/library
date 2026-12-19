#ifndef FIRIEXP_LIBRARY_FLOW_MAX_FLOW_HLPP_CPP
#define FIRIEXP_LIBRARY_FLOW_MAX_FLOW_HLPP_CPP

template<class T>
class HLPP {
    static_assert(std::is_integral_v<T> && sizeof(T) <= sizeof(long long));
    using Excess = std::conditional_t<sizeof(T) < sizeof(long long), long long, __int128_t>;

    struct Edge {
        int to, rev;
        T cap;
    };

    std::vector<std::vector<Edge>> graph;
    long long edge_count = 0;

public:
    explicit HLPP(int n) : graph(n) {}

    void add_edge(int from, int to, T cap) {
        assert(cap >= 0);
        if (from == to) return;
        int forward = graph[from].size(), reverse = graph[to].size();
        graph[from].push_back({to, reverse, cap});
        graph[to].push_back({from, forward, 0});
        ++edge_count;
    }

    T max_flow(int s, int t) {
        assert(s != t);
        int n = graph.size();
        std::vector<Excess> excess(n);
        std::vector<int> height(n), count(2 * n + 1), current(n);
        std::vector<int> head(count.size()), next(n), queue;
        queue.reserve(n);
        int highest = 0;

        auto activate = [&](int v) {
            if (v == s || v == t) return;
            int h = height[v];
            next[v] = head[h];
            head[h] = v;
            highest = std::max(highest, h);
        };
        auto rebuild_active = [&] {
            std::fill(head.begin(), head.end(), -1);
            highest = 0;
            for (int v = 0; v < n; ++v)
                if (excess[v] > 0) activate(v);
        };
        auto global_relabel = [&] {
            std::fill(height.begin(), height.end(), 2 * n);
            height[t] = 0;
            height[s] = n;
            auto reverse_bfs = [&](int root) {
                queue.clear();
                queue.push_back(root);
                for (int i = 0; i < (int)queue.size(); ++i) {
                    int v = queue[i];
                    for (const auto& e : graph[v]) {
                        if (height[e.to] != 2 * n || graph[e.to][e.rev].cap == 0) continue;
                        height[e.to] = height[v] + 1;
                        queue.push_back(e.to);
                    }
                }
            };
            reverse_bfs(t);
            reverse_bfs(s);
            std::fill(count.begin(), count.end(), 0);
            std::fill(current.begin(), current.end(), 0);
            for (int h : height) ++count[h];
            rebuild_active();
        };

        for (auto& e : graph[s]) {
            graph[e.to][e.rev].cap += e.cap;
            excess[e.to] += e.cap;
            e.cap = 0;
        }
        global_relabel();

        long long scanned = 0;
        while (highest > 0) {
            if (head[highest] == -1) {
                --highest;
                continue;
            }
            int v = head[highest];
            head[highest] = next[v];
            int& i = current[v];
            while (excess[v] > 0 && i < (int)graph[v].size()) {
                auto& e = graph[v][i];
                ++scanned;
                if (e.cap > 0 && height[v] == height[e.to] + 1) {
                    T pushed = excess[v] < e.cap ? T(excess[v]) : e.cap;
                    e.cap -= pushed;
                    graph[e.to][e.rev].cap += pushed;
                    excess[v] -= pushed;
                    if (e.to != s) {
                        if (excess[e.to] == 0) activate(e.to);
                        excess[e.to] += pushed;
                    }
                } else {
                    ++i;
                }
            }
            if (excess[v] > 0) {
                int old = height[v], new_height = 2 * n;
                for (const auto& e : graph[v]) {
                    if (e.cap > 0) new_height = std::min(new_height, height[e.to] + 1);
                }
                scanned += graph[v].size();
                --count[old];
                ++count[new_height];
                height[v] = new_height;
                i = 0;
                if (old < n && count[old] == 0) {
                    for (int u = 0; u < n; ++u) {
                        int h = height[u];
                        if (old < h && h < n) {
                            --count[h];
                            ++count[n + 1];
                            height[u] = n + 1;
                            current[u] = 0;
                        }
                    }
                    rebuild_active();
                } else {
                    activate(v);
                }
            }
            if (scanned >= 4 * edge_count + n) {
                global_relabel();
                scanned = 0;
            }
        }
        assert(excess[t] <= std::numeric_limits<T>::max());
        return T(excess[t]);
    }
};

#endif

/**
 * @brief Highest-Label Preflow-Push
 */
