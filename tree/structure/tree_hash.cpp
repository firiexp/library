#ifndef FIRIEXP_LIBRARY_TREE_TREE_HASH_CPP
#define FIRIEXP_LIBRARY_TREE_TREE_HASH_CPP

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

    explicit TreeHash(int n)
        : n(n), g(n), parent(n, -1), hash_id(n, -1), kind_count(0) {}

    void add_edge(int u, int v) {
        g[u].push_back(v);
        g[v].push_back(u);
    }

    vector<int> build(int root = 0) {
        if (n == 0) return {};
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
        return hash_id[v];
    }

    int kinds() const {
        return kind_count;
    }
};

#endif

/**
 * @brief 木ハッシュ(Tree Hash)
 */
