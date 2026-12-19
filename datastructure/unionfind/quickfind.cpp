#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_QUICKFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_QUICKFIND_CPP

struct QuickFind {
    struct MergeResult {
        int keep, absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };

    int n, forest_size;
    vector<int> roots;
    vector<vector<int>> v;
    explicit QuickFind(int n) : n(n), forest_size(n) {
        v.resize(n);
        for (int i = 0; i < n; ++i) v[i].emplace_back(i);
        roots.resize(n);
        iota(roots.begin(),roots.end(), 0);
    }
 
    int root(int a) const { return roots[a]; }
    int size(int a) const { return int(v[roots[a]].size()); }
    int count() const { return forest_size; }
    template<class F>
    MergeResult unite(int a, int b, F&& on_merge) {
        if (same(a, b)) return {roots[a], -1};
        a = roots[a], b = roots[b];
        if(v[a].size() < v[b].size()) swap(a, b);
        on_merge(a, b);
        for (auto &&i : v[b]) {
            v[a].emplace_back(i);
            roots[i] = a;
        }
        v[b].clear();
        v[b].shrink_to_fit();
        --forest_size;
        return {a, b};
    }
    MergeResult unite(int a, int b) {
        return unite(a, b, [](int, int) {});
    }
    bool same(int a, int b) const { return roots[a] == roots[b]; }
    const vector<int>& components(int x) const { return v[roots[x]];}
};

#endif

/**
 * @brief Quick Find（頂点一覧を持つ素集合）
 */
