#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP

class PartiallyPersistentUnionFind {
    struct Node {
        int parent_or_size = -1;
        int history = -1;
        long long linked_at = numeric_limits<long long>::max();
    };

    vector<Node> nodes;
    vector<vector<pair<int, int>>> histories;
    int time = 0;

public:
    explicit PartiallyPersistentUnionFind(int n) : nodes(n) {}

    int root(int t, int v) const {
        assert(0 <= t && t <= time);
        while (nodes[v].linked_at <= t) v = nodes[v].parent_or_size;
        return v;
    }

    bool same(int t, int u, int v) const {
        return root(t, u) == root(t, v);
    }

    int size(int t, int v) const {
        int r = root(t, v);
        if (nodes[r].history == -1) return 1;
        const auto& history = histories[nodes[r].history];
        auto it = upper_bound(history.begin(), history.end(), t,
                              [](int t, const auto& entry) { return t < entry.first; });
        return it == history.begin() ? 1 : prev(it)->second;
    }

    int unite(int u, int v) {
        u = root(time, u);
        v = root(time, v);
        if (u != v) {
            if (nodes[u].parent_or_size > nodes[v].parent_or_size) swap(u, v);
            int merged_size = -nodes[u].parent_or_size - nodes[v].parent_or_size;
            if (nodes[u].history == -1) {
                nodes[u].history = histories.size();
                histories.emplace_back();
            }
            histories[nodes[u].history].emplace_back(time + 1, merged_size);
            nodes[u].parent_or_size = -merged_size;
            nodes[v].parent_or_size = u;
            nodes[v].linked_at = time + 1;
        }
        return ++time;
    }

    int same_time(int u, int v) const {
        int t = 0;
        while (u != v) {
            if (nodes[u].linked_at > nodes[v].linked_at) swap(u, v);
            if (nodes[u].parent_or_size < 0) return -1;
            t = nodes[u].linked_at;
            u = nodes[u].parent_or_size;
        }
        return t;
    }
};

#endif

/**
 * @brief 部分永続UnionFind
 */
