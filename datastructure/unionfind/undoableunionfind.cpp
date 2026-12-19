#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLEUNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLEUNIONFIND_CPP

class UndoableUnionFind {
    struct Change {
        int a, b, size_a, size_b;
    };
    vector<int> uni;
    vector<Change> hist;
    int forest_size;
    int snap = 0;

public:
    struct MergeResult {
        int keep, absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };

    explicit UndoableUnionFind(int sz) : uni(sz, -1), forest_size(sz) {}

    int root(int a) const {
        if (uni[a] < 0) return a;
        return root(uni[a]);
    }

    bool same(int a, int b) const {
        return root(a) == root(b);
    }

    MergeResult unite(int a, int b) {
        a = root(a);
        b = root(b);
        hist.push_back({a, b, uni[a], uni[b]});
        if (a == b) return {a, -1};
        if (uni[a] > uni[b]) swap(a, b);
        uni[a] += uni[b];
        uni[b] = a;
        forest_size--;
        return {a, b};
    }

    int count() const { return forest_size; }
    int size(int i) const { return -uni[root(i)]; }

    int get_state() const {
        return int(hist.size());
    }

    void undo() {
        assert(!hist.empty());
        auto [a, b, size_a, size_b] = hist.back();
        hist.pop_back();
        if (a != b) ++forest_size;
        uni[a] = size_a;
        uni[b] = size_b;
    }

    int snapshot() {
        snap = get_state();
        return snap;
    }

    void rollback(int state = -1) {
        if (state == -1) state = min(snap, get_state());
        assert(0 <= state && state <= get_state());
        while (get_state() > state) undo();
    }
};

#endif

/**
 * @brief 取り消し可能な Union-Find
 */
