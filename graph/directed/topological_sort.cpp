#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_TOPOLOGICAL_SORT_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_TOPOLOGICAL_SORT_CPP

vector<int> topological_sort(const vector<vector<int>> &g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = g.size();
    if (!n) return {};
    enum : unsigned char { unseen, active, done };
    vector<unsigned char> state(n);
    struct Frame {
        int vertex;
        const int *next;
    };
    constexpr int limit = 32;
    Frame local[limit];
    unique_ptr<Frame[]> large(n > limit ? new Frame[n] : nullptr);
    Frame *path = large ? large.get() : local;
    int depth = 0;
    vector<int> ord;
    ord.reserve(n);
    for (int root = 0; root < n; ++root) {
        if (state[root] != unseen) continue;
        int v = root;
        auto next = g[v].data();
        state[v] = active;
        while (true) {
            auto end = g[v].data() + g[v].size();
            while (next != end) {
                assert(0 <= *next && *next < n);
                if (state[*next] != done) break;
                ++next;
            }
            if (next == end) {
                state[v] = done;
                ord.push_back(v);
                if (!depth) break;
                v = path[--depth].vertex;
                next = path[depth].next;
            } else {
                int to = *next;
                if (state[to] == active) return {};
                path[depth++] = {v, next + 1};
                v = to;
                next = g[v].data();
                state[v] = active;
            }
        }
    }
    reverse(ord.begin(), ord.end());
    return ord;
}

vector<int> topological_sort_lexmin(const vector<vector<int>> &g) {
    int n = g.size();
    vector<int> indegree(n), ord;
    ord.reserve(n);
    for (const auto &edges : g) {
        for (int to : edges) ++indegree[to];
    }
    priority_queue<int, vector<int>, greater<int>> ready;
    for (int v = 0; v < n; ++v) {
        if (indegree[v] == 0) ready.push(v);
    }
    while (!ready.empty()) {
        int v = ready.top();
        ready.pop();
        ord.push_back(v);
        for (int to : g[v]) {
            if (--indegree[to] == 0) ready.push(to);
        }
    }
    if ((int)ord.size() != n) return {};
    return ord;
}

#endif

/**
 * @brief トポロジカルソート(Topological Sort)
 */
