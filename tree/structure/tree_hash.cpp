#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_HASH_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_HASH_CPP

namespace tree_hash_detail {
template <class Index, class VisitChild>
Index classify(const vector<Index> &parent, vector<Index> &remaining,
        vector<Index> &label, VisitChild visit_child) {
    Index n = parent.size();
    label.assign(n, 0);
    Index state_count = 1;
    for (Index v = 0; v < n; ++v) {
        Index p = parent[v];
        if (remaining[v] == 0 && p != v) {
            Index leaves = ++label[p];
            state_count = max(state_count, Index(leaves + 1));
            visit_child(p, v, remaining[p] - leaves);
        }
    }
    vector<Index> head(n, n), next(n), transition(n), classes;
    auto enqueue = [&](Index v) {
        Index state = label[v];
        if (head[state] == n) classes.push_back(state);
        next[v] = head[state];
        head[state] = v;
    };
    for (Index v = 0; v < n; ++v) {
        if (remaining[v] == 0) continue;
        remaining[v] -= label[v];
        if (remaining[v] == 0) enqueue(v);
    }
    for (Index id = 0; id < (Index)classes.size(); ++id) {
        Index first_extension = state_count;
        for (Index v = head[classes[id]]; v != n; v = next[v]) {
            label[v] = id + 1;
            Index p = parent[v];
            if (p == v) continue;
            Index &extension = transition[label[p]];
            if (extension < first_extension) extension = state_count++;
            label[p] = extension;
            Index pos = --remaining[p];
            visit_child(p, v, pos);
            if (pos == 0) enqueue(p);
        }
    }
    return 1 + classes.size();
}
}

struct TreeHash {
    int n;
    vector<vector<int>> g;
    vector<int> parent, order, hash_id;
    int kind_count;
    bool built = false;

    explicit TreeHash(int n)
        : n(n), g(n), parent(n, -1), hash_id(n, -1), kind_count(0) {
        assert(n >= 0);
    }

    static pair<int, vector<int>> classify(const vector<int> &parent) {
        int n = parent.size();
        if (!n) return {0, {}};
        vector<int> remaining(n), label;
        for (int v = 0; v < n; ++v) {
            if (parent[v] != v) ++remaining[parent[v]];
        }
        int kinds = tree_hash_detail::classify(parent, remaining, label, [](int, int, int) {});
        return {kinds, std::move(label)};
    }

    static pair<int, vector<int>> classify(int n, const vector<pair<int, int>> &edges, int root = 0) {
        if (!n) return {0, {}};
        vector<int> neighbor_xor(n), remaining(n, -1), label;
        neighbor_xor[root] = root;
        remaining[root] = 0;
        for (auto [u, v] : edges) {
            neighbor_xor[u] ^= v;
            neighbor_xor[v] ^= u;
            ++remaining[u];
            ++remaining[v];
        }
        int kinds = tree_hash_detail::classify(neighbor_xor, remaining, label, [&](int p, int v, int) {
            neighbor_xor[p] ^= v;
        });
        return {kinds, std::move(label)};
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        g[u].push_back(v);
        g[v].push_back(u);
        built = false;
    }

    vector<int> build(int root = 0) {
        built = true;
        if (n == 0) return {};
        assert(0 <= root && root < n);
        order.clear();
        order.reserve(n);
        parent.assign(n, -1);
        vector<int> st(1, root);
        parent[root] = root;
        while (!st.empty()) {
            int v = st.back();
            st.pop_back();
            order.push_back(v);
            for (int to : g[v]) {
                if (to == parent[v]) continue;
                parent[to] = v;
                st.push_back(to);
            }
        }

        vector<int> remaining(n);
        for (int v = 0; v < n; ++v) remaining[v] = g[v].size() - (v != root);
        kind_count = tree_hash_detail::classify(parent, remaining, hash_id, [](int, int, int) {});
        return hash_id;
    }

    int operator[](int v) const {
        assert(built && 0 <= v && v < n);
        return hash_id[v];
    }

    int kinds() const {
        assert(built);
        return kind_count;
    }
};

#endif

/**
 * @brief 木ハッシュ(Tree Hash)
 */
