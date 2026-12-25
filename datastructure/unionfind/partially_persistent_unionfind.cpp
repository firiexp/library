#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP

class PartiallyPersistentUnionFind {
    struct Node {
        int parent_or_size = -1;
        unsigned linked_at = numeric_limits<unsigned>::max();
    };

    vector<Node> nodes;
    vector<int> first_or_id;
    vector<vector<pair<int, int>>> histories;
    int time = 0;

public:
    explicit PartiallyPersistentUnionFind(int n) {
        assert(n >= 0);
        nodes.resize(n);
        first_or_id.resize(n);
    }

    int root(int t, int v) const {
        assert(0 <= t && t <= time);
        assert(0 <= v && v < int(nodes.size()));
        while (nodes[v].linked_at <= unsigned(t)) v = nodes[v].parent_or_size;
        return v;
    }

    bool same(int t, int u, int v) const {
        return root(t, u) == root(t, v);
    }

    int size(int t, int v) const {
        int r = root(t, v);
        int h = first_or_id[r];
        if (h >= 0) return 1 + (h != 0 && h <= t);
        const auto& history = histories[-h - 1];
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
            int &h = first_or_id[u];
            if (h == 0) h = time + 1;
            else {
                if (h > 0) {
                    histories.emplace_back();
                    histories.back().reserve(2);
                    histories.back().emplace_back(h, 2);
                    h = -int(histories.size());
                }
                histories[-h - 1].emplace_back(time + 1, merged_size);
            }
            nodes[u].parent_or_size = -merged_size;
            nodes[v].parent_or_size = u;
            nodes[v].linked_at = time + 1;
        }
        return ++time;
    }

    int same_time(int u, int v) const {
        assert(0 <= u && u < int(nodes.size()));
        assert(0 <= v && v < int(nodes.size()));
        int t = 0;
        while (u != v) {
            if (nodes[u].linked_at < nodes[v].linked_at) {
                t = nodes[u].linked_at;
                u = nodes[u].parent_or_size;
            } else {
                if (nodes[v].parent_or_size < 0) return -1;
                t = nodes[v].linked_at;
                v = nodes[v].parent_or_size;
            }
        }
        return t;
    }
};

#endif

/**
 * @brief 部分永続UnionFind
 */
