#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PARTIALLY_PERSISTENT_UNIONFIND_CPP

class PartiallyPersistentUnionFind {
    struct Node {
        int parent_or_size = -1;
        unsigned linked_at = numeric_limits<unsigned>::max();
    };

    struct Entry { int t, size; };

    vector<Node> nodes;
    vector<int> first_or_block;
    vector<Entry> history;
    int time = 0;

    int current(int v) const {
        assert(0 <= v && v < int(nodes.size()));
        while (nodes[v].parent_or_size >= 0) v = nodes[v].parent_or_size;
        return v;
    }

    static size_t start(int h) { return size_t(-1 - h) * 4; }

    size_t append(int &h, size_t length) {
        if (history.empty()) history.reserve(min(nodes.size() * 2, size_t(1) << 20));
        size_t pos = history.size();
        assert(pos / 4 < size_t(numeric_limits<int>::max()));
        history.resize(pos + length);
        history[pos] = {h, 0};
        h = -1 - int(pos / 4);
        return pos;
    }

    void record(int &h, int size) {
        if (!h) {
            h = time + 1;
            return;
        }
        size_t pos;
        if (h > 0) pos = append(h, 4);
        else {
            pos = start(h);
            int prev = history[pos].t;
            size_t cap = prev < 0 ? 2 * (size_t(history[start(prev)].size) + 1) : 4;
            if (size_t(history[pos].size) + 1 == cap) pos = append(h, 2 * cap);
        }
        int i = ++history[pos].size;
        assert(pos + i < history.size());
        history[pos + i] = {time + 1, size};
    }

public:
    explicit PartiallyPersistentUnionFind(int n) {
        assert(n >= 0);
        nodes.resize(n);
        first_or_block.resize(n);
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
        int u = root(t, v);
        if (t == time) return -nodes[u].parent_or_size;
        int h = first_or_block[u];
        while (h < 0) {
            auto p = history.data() + start(h);
            if (t >= p[1].t) {
                int m = p->size;
                if (t >= p[m].t) return p[m].size;
                int l = max(1, m - (p[m].t - t));
                int r = min(m, t - p[1].t + 2);
                if (r - l > 16) {
                    int k = 1 + int(1ULL * (m - 1) * (t - p[1].t) / (p[m].t - p[1].t));
                    assert(l <= k && k < r);
                    if (t < p[k].t) r = k;
                    else if (t < p[k + 1].t) return p[k].size;
                    else l = k + 1;
                }
                for (int n = r - l; n > 1; n -= n / 2) {
                    int j = l + n / 2;
                    if (p[j].t <= t) l = j;
                }
                return p[l].size;
            }
            h = p->t;
        }
        return 1 + (h != 0 && h <= t);
    }

    int unite(int u, int v) {
        assert(time < numeric_limits<int>::max());
        u = current(u);
        v = current(v);
        if (u != v) {
            if (nodes[u].parent_or_size > nodes[v].parent_or_size) swap(u, v);
            int total = -nodes[u].parent_or_size - nodes[v].parent_or_size;
            record(first_or_block[u], total);
            nodes[u].parent_or_size = -total;
            nodes[v] = {u, unsigned(time + 1)};
        }
        return ++time;
    }

    int same_time(int u, int v) const {
        assert(0 <= u && u < int(nodes.size()));
        assert(0 <= v && v < int(nodes.size()));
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
