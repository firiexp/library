#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNIONFIND_CPP

class UnionFind {
    vector<int> uni;
    int forest_size;

public:
    struct MergeResult {
        int keep;
        int absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };

    explicit UnionFind(int n) : forest_size(n) {
        assert(n >= 0);
        uni.assign(n, -1);
    }

    int root(int a) {
        assert(0 <= a && a < int(uni.size()));
        while (uni[a] >= 0) {
            int p = uni[a], g = uni[p];
            if (g < 0) return p;
            uni[a] = g;
            a = g;
        }
        return a;
    }

    MergeResult unite(int a, int b) {
        a = root(a);
        b = root(b);
        if (a == b) return {a, -1};
        if (uni[a] > uni[b]) swap(a, b);
        uni[a] += uni[b];
        uni[b] = a;
        --forest_size;
        return {a, b};
    }

    int count() const { return forest_size; }
    int size(int i) { return -uni[root(i)]; }
    bool same(int a, int b) { return root(a) == root(b); }

    vector<vector<int>> groups() {
        vector<vector<int>> result;
        result.reserve(forest_size);
        for (int x : uni) if (x < 0) result.emplace_back().reserve(-x);
        int id = 0;
        for (int &x : uni) if (x < 0) x = --id;
        for (int v = 0; v < int(uni.size()); ++v) {
            int r = v;
            while (uni[r] >= 0) r = uni[r];
            int a = v;
            while (a != r && uni[a] != r) {
                int p = uni[a];
                uni[a] = r;
                a = p;
            }
            result[-uni[r] - 1].push_back(v);
        }
        for (int &x : uni) if (x < 0) x = -int(result[-x - 1].size());
        return result;
    }
};

#endif

/**
 * @brief UnionFind(素集合データ構造)
 */
