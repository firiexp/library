struct QuickFind {
    int n;
    vector<int> roots;
    vector<vector<int>> v;
    explicit QuickFind(int n) : n(n) {
        v.resize(n);
        for (int i = 0; i < n; ++i) v[i].emplace_back(i);
        roots.resize(n);
        iota(roots.begin(),roots.end(), 0);
    }
 
    int root(int a){ return roots[a]; }
    size_t size(int a){ return v[roots[a]].size(); }
    template<class F>
    bool unite(int a, int b, F&& on_merge) {
        if(same(a, b)) return false;
        a = roots[a], b = roots[b];
        if(v[a].size() < v[b].size()) swap(a, b);
        on_merge(a, b);
        for (auto &&i : v[b]) {
            v[a].emplace_back(i);
            roots[i] = a;
        }
        v[b].clear();
        v[b].shrink_to_fit();
        return true;
    }
    bool unite(int a, int b) {
        return unite(a, b, [](int, int) {});
    }
    bool same(int a, int b){ return roots[a] == roots[b]; }
    const vector<int>& components(int x){ return v[roots[x]];}
};

/**
 * @brief Quick Find
 */
