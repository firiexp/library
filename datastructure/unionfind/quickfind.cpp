#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_QUICKFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_QUICKFIND_CPP

struct QuickFind {
    struct MergeResult {
        int keep, absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };
    struct ComponentRange {
        const int *first;
        int n;
        const int *begin() const { return first; }
        const int *end() const { return first + n; }
        int size() const { return n; }
        int operator[](int i) const {
            assert(0 <= i && i < n);
            return first[i];
        }
    };

    int n, forest_size;
    vector<int> roots, sizes;
    vector<vector<int>> v;

    explicit QuickFind(int n) : n(n), forest_size(n) {
        assert(n >= 0);
        roots.resize(n);
        iota(roots.begin(), roots.end(), 0);
        v.resize(n);
        sizes.assign(n, 1);
    }
    int root(int a) const {
        assert(0 <= a && a < n);
        return roots[a];
    }
    int size(int a) const { return sizes[root(a)]; }
    int count() const { return forest_size; }

    template<class F>
    MergeResult unite(int a, int b, F&& on_merge) {
        a = root(a), b = root(b);
        if (a == b) return {a, -1};
        if (sizes[a] < sizes[b]) swap(a, b);
        on_merge(a, b);
        if (sizes[a] == 1) {
            v[a] = {a, b};
            roots[b] = a;
        } else if (sizes[b] == 1) {
            v[a].push_back(b);
            roots[b] = a;
        } else {
            v[a].insert(v[a].end(), v[b].begin(), v[b].end());
            for (int i : v[b]) roots[i] = a;
            vector<int>().swap(v[b]);
        }
        sizes[a] += sizes[b];
        --forest_size;
        return {a, b};
    }
    MergeResult unite(int a, int b) {
        return unite(a, b, [](int, int) {});
    }
    bool same(int a, int b) const { return root(a) == root(b); }
    ComponentRange components(int x) const {
        x = root(x);
        if (sizes[x] == 1) return {&roots[x], 1};
        return {v[x].data(), sizes[x]};
    }
};

#endif

/**
 * @brief Quick Find（頂点一覧を持つ素集合）
 */
