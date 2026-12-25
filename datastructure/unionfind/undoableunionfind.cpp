#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLEUNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLEUNIONFIND_CPP

class UndoableUnionFind {
    struct Change {
        int a, b, size_a, size_b, time;
    };
    union Slot {
        Change value;
        Slot() {}
    };
    vector<int> uni;
    vector<Slot> hist;
    int state = 0, used = 0;
    int snap = 0;

    void restore() {
        assert(!hist.empty());
        assert(used > 0);
        auto [a, b, size_a, size_b, time] = hist[--used].value;
        uni[a] = size_a;
        uni[b] = size_b;
    }

public:
    struct MergeResult {
        int keep, absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };

    explicit UndoableUnionFind(int sz) {
        assert(sz >= 0);
        uni.assign(sz, -1);
        hist.resize(sz);
    }

    int root(int a) const {
        assert(0 <= a && a < int(uni.size()));
        if (uni[a] < 0) return a;
        return root(uni[a]);
    }

    bool same(int a, int b) const {
        return root(a) == root(b);
    }

    MergeResult unite(int a, int b) {
        a = root(a);
        b = root(b);
        ++state;
        if (a == b) return {a, -1};
        int sa = uni[a], sb = uni[b];
        hist[used++].value = {a, b, sa, sb, state};
        if (sa > sb) swap(a, b);
        uni[a] = sa + sb;
        uni[b] = a;
        return {a, b};
    }

    int count() const { return (int)uni.size() - used; }
    int size(int i) const { return -uni[root(i)]; }

    int get_state() const { return state; }

    void undo() {
        assert(get_state() > 0);
        if (used && hist[used - 1].value.time == state) restore();
        --state;
    }

    int snapshot() {
        snap = get_state();
        return snap;
    }

    void rollback(int state = -1) {
        if (state == -1) state = min(snap, get_state());
        assert(0 <= state && state <= get_state());
        while (used && hist[used - 1].value.time > state) restore();
        this->state = state;
    }
};

#endif

/**
 * @brief 取り消し可能な Union-Find
 */
