#ifndef FIRIEXP_LIBRARY_FLOW_MAX_FLOW_HLPP_CPP
#define FIRIEXP_LIBRARY_FLOW_MAX_FLOW_HLPP_CPP

template<class T = long long>
class HLPP {
    static_assert(std::is_integral_v<T> && sizeof(T) <= sizeof(long long));

    struct Excess {
        using Word = std::conditional_t<(sizeof(T) <= sizeof(unsigned)), unsigned, unsigned long long>;
        Word low = 0;
        int high = 0;

        explicit operator bool() const { return high || low; }
        void operator+=(T x) {
            low += Word(x);
            high += low < Word(x);
        }
        void operator-=(T x) {
            high -= low < Word(x);
            low -= Word(x);
        }
        T take(T limit) const { return high || low >= Word(limit) ? limit : T(low); }
        T value() const {
            assert(!high && low <= Word(std::numeric_limits<T>::max()));
            return T(low);
        }
    };

    struct Edge {
        int to, rev;
        T cap;
        Edge() {}
        Edge(int v, int r, T c) : to(v), rev(r), cap(c) {}
    };

    std::vector<std::vector<Edge>> graph;
    std::vector<Excess> excess;
    std::vector<int> current;
    long long edge_count = 0;
    int source = -1;

    void build() {
        for (int i = 0; i < (int)graph.size(); ++i) {
            int degree = graph[i].size();
            graph[i].resize(degree + current[i]);
            current[i] = degree;
        }
        for (int u = 0; u < (int)graph.size(); ++u) {
            for (int j = 0; j < current[u]; ++j) {
                auto& e = graph[u][j];
                e.rev += current[e.to];
                graph[e.to][e.rev] = {u, j, 0};
            }
        }
    }

    void send(int s, int t) {
        int n = graph.size();
        std::vector<int> height(n, n), active(n, -1), idle(n, -1), next(n), prev(n);
        int highest = 0;
        auto activate = [&](int v) {
            int h = height[v];
            next[v] = active[h];
            active[h] = v;
            highest = std::max(highest, h);
        };
        auto rest = [&](int v) {
            int& head = idle[height[v]];
            if (head != -1) prev[head] = v;
            next[v] = head;
            prev[v] = -1;
            head = v;
        };
        auto global_relabel = [&](bool initial) {
            height[t] = 0;
            if (s != -1) height[s] = -1;
            auto& queue = next;
            int tail = 1;
            queue[0] = t;
            for (int i = 0; i < tail && tail < n - (s != -1); ++i) {
                int v = queue[i];
                for (int j = initial ? current[v] : 0; j < (int)graph[v].size(); ++j) {
                    const auto& e = graph[v][j];
                    if (height[e.to] != n) continue;
                    if (!initial && graph[e.to][e.rev].cap == 0) continue;
                    height[e.to] = height[v] + 1;
                    queue[tail++] = e.to;
                }
            }
            if (s != -1) height[s] = n;
            highest = 0;
            for (int v = 0; v < n; ++v) {
                if (height[v] == n || v == t) continue;
                current[v] = 0;
                if (excess[v]) activate(v);
                else rest(v);
            }
        };
        if (s != -1) {
            for (auto& e : graph[s]) {
                if (!e.cap) continue;
                graph[e.to][e.rev].cap += e.cap;
                excess[e.to] += e.cap;
                excess[s] -= e.cap;
                e.cap = 0;
            }
        }
        global_relabel(source == -1);
        long long scanned = 0;
        while (highest > 0) {
            int v = active[highest];
            if (v == -1) {
                --highest;
                continue;
            }
            active[highest] = next[v];
            int& i = current[v];
            int h = height[v];
            while (excess[v] && i < (int)graph[v].size()) {
                auto& e = graph[v][i];
                ++scanned;
                int w = e.to;
                if (e.cap == 0 || height[w] != h - 1) {
                    ++i;
                    continue;
                }
                T pushed = excess[v].take(e.cap);
                e.cap -= pushed;
                graph[w][e.rev].cap += pushed;
                excess[v] -= pushed;
                if (w != t && !excess[w]) {
                    if (prev[w] == -1) idle[h - 1] = next[w];
                    else next[prev[w]] = next[w];
                    if (next[w] != -1) prev[next[w]] = prev[w];
                    activate(w);
                }
                excess[w] += pushed;
            }
            if (!excess[v]) {
                rest(v);
            } else if (idle[h] == -1 && active[h] == -1) {
                height[v] = n;
                for (++h; h < n && idle[h] != -1; ++h) {
                    for (int u = idle[h]; u != -1; u = next[u]) height[u] = n;
                    idle[h] = -1;
                }
            } else {
                int low = n - 1;
                for (const auto& e : graph[v]) {
                    if (e.cap > 0) low = std::min(low, height[e.to]);
                }
                scanned += graph[v].size();
                height[v] = low + 1;
                i = 0;
                if (height[v] < n) activate(v);
            }
            if (scanned >= 4 * edge_count + n) {
                std::fill(height.begin(), height.end(), n);
                std::fill(active.begin(), active.end(), -1);
                std::fill(idle.begin(), idle.end(), -1);
                global_relabel(false);
                scanned = 0;
            }
        }
    }

public:
    explicit HLPP(int n) : graph(n), excess(n), current(n) {}

    void add_edge(int from, int to, T cap) {
        if constexpr (std::is_signed_v<T>) assert(cap >= 0);
        if (from == to || !cap) return;
        ++edge_count;
        if (source == -1) {
            auto& row = graph[from];
            std::size_t degree = row.size() + current[from] + 1;
            if (degree > row.capacity())
                row.reserve(row.empty() ? std::max<std::size_t>(2, degree) : 2 * degree);
            row.emplace_back(to, current[to]++, cap);
            return;
        }
        int forward = graph[from].size(), reverse = graph[to].size();
        graph[from].emplace_back(to, reverse, cap);
        graph[to].emplace_back(from, forward, 0);
    }

    T max_flow(int s, int t) {
        assert(s != t);
        if (source == -1) build();
        else if (source != s && excess[source]) send(-1, source);
        send(s, t);
        source = s;
        T result = excess[t].value();
        excess[t] = {};
        excess[s] += result;
        return result;
    }
};

#endif

/**
 * @brief Highest-Label Preflow-Push
 */
