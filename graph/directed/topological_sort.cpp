#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_TOPOLOGICAL_SORT_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_TOPOLOGICAL_SORT_CPP

inline vector<int> topological_sort(const vector<vector<int>> &g) {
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

inline vector<int> topological_sort_lexmin(const vector<vector<int>> &g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = g.size();
    if (!n) return {};
    bool increasing = g.back().empty();
    for (int v = 0; v < n && increasing; ++v) {
        for (int to : g[v]) {
            assert(0 <= to && to < n);
            if (to > v) continue;
            if (to == v) return {};
            increasing = false;
            break;
        }
    }
    if (increasing) {
        vector<int> ord(n);
        iota(ord.begin(), ord.end(), 0);
        return ord;
    }
    vector<int> indegree(n), ord;
    for (const auto &edges : g) {
        for (int to : edges) {
            assert(0 <= to && to < n);
            assert(indegree[to] < numeric_limits<int>::max());
            ++indegree[to];
        }
    }
    auto first = find(indegree.begin(), indegree.end(), 0);
    if (first == indegree.end()) return {};
    ord.reserve(n);
    unique_ptr<int[]> heap(new int[g.size() + 1]);
    unsigned count = 0;
    for (auto it = first; it != indegree.end(); it = find(it + 1, indegree.end(), 0))
        heap[++count] = it - indegree.begin();
    while (count) {
        int v = heap[1];
        ord.push_back(v);
        int next = n;
        for (int to : g[v]) {
            if (--indegree[to]) continue;
            if (next == n) next = to;
            else {
                unsigned i = ++count;
                while (i / 2 > 1 && heap[i / 2] > to) {
                    heap[i] = heap[i / 2];
                    i /= 2;
                }
                heap[i] = to;
            }
        }
        if (next == n) next = heap[count--];
        unsigned i = 1;
        while (2 * i <= count) {
            unsigned j = 2 * i;
            if (j < count && heap[j + 1] < heap[j]) ++j;
            if (next < heap[j]) break;
            heap[i] = heap[j];
            i = j;
        }
        heap[i] = next;
    }
    if ((int)ord.size() != n) return {};
    return ord;
}

#endif

/**
 * @brief トポロジカルソート(Topological Sort)
 */
