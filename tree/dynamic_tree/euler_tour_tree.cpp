#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_EULER_TOUR_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_EULER_TOUR_TREE_CPP

struct EulerTourTree {
    struct SubtreeInfo {
        int size;
        long long sum;
    };

    using U = unsigned long long;

    static constexpr int width = 40;

    struct Node {
        int c[2] = {}, parent = 0, height = 0, count = 0, len = 0;
        U sum = 0, lazy = 0;
    };
    struct Block { int a[width]; };
    vector<Block> blocks;
    int n;
    vector<int> owner, groups;
    vector<U> value;
    vector<Node> nodes;
    int free_head[2] = {}, next_id[2] = {2, 1}, free_edge = -1;
    struct Edge { int a, b, next; };
    vector<int> head;
    vector<Edge> edges;
    int pending_u = -1, pending_v = -1;
    int shift_bits = 63;
    U salt = (U(chrono::steady_clock::now().time_since_epoch().count()) * 0x9e3779b97f4a7c15ULL) | 1;

    explicit EulerTourTree(const vector<long long> &values) :
            n(values.size()), owner(n), groups(n, -1), value(values.size() + 1) {
        assert(values.size() <= (size_t(numeric_limits<int>::max()) + 2) / 3);
        copy(values.begin(), values.end(), value.begin());
        int cap = 2;
        while (cap < n) cap *= 2, --shift_bits;
        head.assign(cap, -1);
        nodes.reserve(size_t(n) * 10 / width + 32);
        blocks.reserve(size_t(n) * 5 / width + 16);
        nodes.emplace_back();
        owner.reserve(size_t(n) * 3);
        edges.reserve(n);
    }

    bool connected(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return true;
        if (!groups.empty()) return leader(u) == leader(v);
        flush();
        int a = owner[u], b = owner[v];
        if (!a || !b) return false;
        while (nodes[a].parent && nodes[b].parent) {
            a = nodes[a].parent;
            b = nodes[b].parent;
        }
        return root(a) == root(b);
    }

    bool link(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (!groups.empty()) {
            int a = leader(u), b = leader(v);
            if (a == b) return false;
            int next_u = groups[u] == -1 ? u : owner[u];
            int next_v = groups[v] == -1 ? v : owner[v];
            if (groups[a] > groups[b]) swap(a, b);
            groups[a] += groups[b];
            groups[b] = a;
            int e = new_edge(u, v);
            int x = e + (u > v), y = e + (u < v);
            owner[x] = next_v;
            owner[y] = next_u;
            owner[u] = x;
            owner[v] = y;
            return true;
        }
        if (connected(u, v)) return false;
        pending_u = min(u, v);
        pending_v = max(u, v);
        return true;
    }

    bool cut(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u > v) swap(u, v);
        if (pending_u == u && pending_v == v) {
            pending_u = -1;
            return true;
        }
        flush();
        int *it = locate(u, v);
        if (*it < 0) return false;
        materialize();
        int id = *it, e = n + 2 * id;
        *it = edges[id].next;
        edges[id].next = free_edge;
        free_edge = id;
        auto [a, b] = split(e, -1);
        int last;
        auto [c, d] = split(e + 1, -1, &last);
        if (last != a) {
            settle(c);
            settle(join(d, a));
        } else {
            settle(d);
            settle(join(b, c));
        }
        return true;
    }

    void subtree_add(int v, int p, long long delta) {
        if (whole(v, p)) {
            if (owner[v]) apply(root(owner[v]), delta);
            else value[v] += delta;
            return;
        }
        auto [a, b] = endpoints(v, p);
        auto x = interval<true>(a, b, delta);
        if (x.count < 0) apply(x.root, delta);
    }

    SubtreeInfo subtree_info(int v, int p) {
        if (whole(v, p)) {
            if (!owner[v]) return {1, signed_sum(value[v])};
            auto &r = nodes[root(owner[v])];
            return {r.count, signed_sum(r.sum)};
        }
        auto [a, b] = endpoints(v, p);
        auto x = interval<false>(a, b, 0);
        if (x.count < 0) {
            x.sum += nodes[x.root].sum;
            x.count += nodes[x.root].count;
        }
        return {x.count, signed_sum(x.sum)};
    }

    long long subtree_sum(int v, int p) {
        return subtree_info(v, p).sum;
    }

    void vertex_add(int v, long long delta) {
        assert(0 <= v && v < n);
        value[v] += delta;
        if (!groups.empty()) return;
        for (int i = owner[v]; i; i = nodes[i].parent) nodes[i].sum += delta;
    }

    long long get(int v) const {
        assert(0 <= v && v < n);
        U x = value[v];
        if (!groups.empty()) return signed_sum(x);
        for (int i = owner[v]; i; i = nodes[i].parent) x += nodes[i].lazy;
        return signed_sum(x);
    }

private:
    bool whole(int v, int p) {
        assert(0 <= v && v < n && -1 <= p && p < n && p != v);
        if (p >= 0 && min(v, p) == pending_u && max(v, p) == pending_v) return true;
        materialize();
        return p == -1;
    }

    int leader(int u) {
        while (groups[u] >= 0) {
            int p = groups[u];
            if (groups[p] < 0) return p;
            u = groups[u] = groups[p];
        }
        return u;
    }

    int build(int &v, int len, int leaves) {
        if (leaves == 1) {
            int a[width];
            for (int i = 0; i < len; ++i) {
                a[i] = v;
                v = owner[v];
            }
            return leaf(a, len);
        }
        int count = leaves / 2;
        int m = (long long)count * len / leaves;
        int a = build(v, m, count);
        int b = build(v, len - m, leaves - count);
        return bind(allocate(), a, b);
    }

    void flush() {
        if (pending_u < 0) return;
        int u = pending_u, v = pending_v, e = new_edge(u, v);
        pending_u = -1;
        auto [a, b] = split(u, e);
        auto [c, d] = split(v, e + 1);
        int x = join(a, d), y = join(c, b);
        join(x, y);
    }

    void materialize() {
        if (groups.empty()) return flush();
        for (auto &e : edges) {
            for (int u : {e.a, e.b}) if (groups[u] < -1) {
                int k = u, len = int(-3LL * groups[u] - 2);
                build(k, len, 1 + (len - 1) / width);
                groups[u] = 0;
            }
        }
        vector<int>().swap(groups);
    }

    static long long signed_sum(U x) {
        if (x <= U(numeric_limits<long long>::max())) return (long long)x;
        return -1 - (long long)~x;
    }

    int bucket(int a, int b) const {
        return ((U(a) << 32 | unsigned(b)) * salt) >> shift_bits;
    }

    int *locate(int a, int b) {
        int *i = &head[bucket(a, b)];
        while (*i >= 0) {
            auto &e = edges[*i];
            if (e.a == a && e.b == b) break;
            i = &e.next;
        }
        return i;
    }

    pair<int, int> endpoints(int v, int p) {
        assert(0 <= p && p < n);
        int i = *locate(min(v, p), max(v, p));
        assert(i >= 0);
        int e = n + 2 * i;
        return {e + (v > p), e + (p > v)};
    }

    int new_edge(int u, int v) {
        if (u > v) swap(u, v);
        int i = free_edge;
        if (i == -1) {
            i = edges.size();
            edges.emplace_back();
            owner.resize(owner.size() + 2);
        } else free_edge = edges[i].next;
        int &h = head[bucket(u, v)];
        edges[i] = {u, v, h};
        h = i;
        return n + 2 * i;
    }

    int allocate(bool leaf = false) {
        int &h = free_head[leaf];
        if (h) {
            int w = h;
            h = nodes[w].parent;
            return w;
        }
        int w = next_id[leaf];
        next_id[leaf] += 2;
        if (w >= int(nodes.size())) nodes.resize(w + 1);
        if (leaf) blocks.emplace_back();
        return w;
    }

    void release(int i) {
        int &h = free_head[i & 1];
        nodes[i].parent = h;
        h = i;
    }

    int root(int v) const {
        while (nodes[v].parent) v = nodes[v].parent;
        return v;
    }

    void apply(int i, U delta) {
        if (!i) return;
        auto &t = nodes[i];
        t.lazy += delta;
        t.sum += delta * t.count;
    }

    void push(int i) {
        assert(i && !(i & 1));
        auto &t = nodes[i];
        if (!t.lazy) return;
        apply(t.c[0], t.lazy);
        apply(t.c[1], t.lazy);
        t.lazy = 0;
    }

    void settle(int v) {
        assert(v && !nodes[v].parent && nodes[v].count > 0);
        if (nodes[v].count != 1) return;
        assert(nodes[v].len == 1);
        int u = blocks[v >> 1].a[0];
        value[u] += nodes[v].lazy;
        owner[u] = 0;
        release(v);
    }

    int leaf(const int *a, int len) {
        if (!len) return 0;
        int i = allocate(true);
        auto &t = nodes[i];
        t.len = len;
        t.height = 1;
        t.count = t.parent = 0;
        t.sum = t.lazy = 0;
        for (int j = 0; j < len; ++j) {
            int v = a[j];
            blocks[i >> 1].a[j] = v;
            owner[v] = i;
            t.count += v < n;
            t.sum += value[min(v, n)];
        }
        return i;
    }

    int bind(int i, int a, int b) {
        assert(a && b && abs(nodes[a].height - nodes[b].height) <= 1);
        auto &t = nodes[i];
        t.parent = t.len = 0;
        t.c[0] = a;
        t.c[1] = b;
        nodes[a].parent = nodes[b].parent = i;
        t.height = 1 + max(nodes[a].height, nodes[b].height);
        t.count = nodes[a].count + nodes[b].count;
        t.sum = nodes[a].sum + nodes[b].sum;
        t.lazy = 0;
        return i;
    }

    int balance(int i, int a, int b) {
        if (abs(nodes[a].height - nodes[b].height) <= 1) return bind(i, a, b);
        if (nodes[a].height > nodes[b].height) {
            push(a);
            int x = nodes[a].c[0], y = nodes[a].c[1];
            if (nodes[x].height >= nodes[y].height) return bind(a, x, bind(i, y, b));
            push(y);
            return bind(y, bind(a, x, nodes[y].c[0]), bind(i, nodes[y].c[1], b));
        }
        push(b);
        int x = nodes[b].c[0], y = nodes[b].c[1];
        if (nodes[x].height <= nodes[y].height) return bind(b, bind(i, a, x), y);
        push(x);
        return bind(x, bind(i, a, nodes[x].c[0]), bind(b, nodes[x].c[1], y));
    }

    void shift(int i, int j, int cnt, bool front) {
        auto &a = nodes[i], &b = nodes[j];
        assert(0 <= cnt && cnt <= a.len && b.len + cnt <= width);
        int *p = blocks[i >> 1].a, *q = blocks[j >> 1].a;
        int src = front ? a.len - cnt : 0, dest = front ? 0 : b.len;
        if (front) copy_backward(q, q + b.len, q + b.len + cnt);
        U delta = a.lazy - b.lazy, sum = 0;
        int count = 0;
        for (int k = 0; k < cnt; ++k) {
            int v = p[src + k];
            q[dest + k] = v;
            owner[v] = j;
            count += v < n;
            sum += value[min(v, n)];
        }
        if (delta) {
            for (int k = 0; k < cnt; ++k) value[min(p[src + k], n)] += delta;
            value[n] = 0;
        }
        a.len -= cnt;
        b.len += cnt;
        if (!front && cnt) copy(p + cnt, p + cnt + a.len, p);
        sum += a.lazy * count;
        a.count -= count;
        a.sum -= sum;
        b.count += count;
        b.sum += sum;
    }

    int join(int a, int b) {
        if (!a || !b) {
            nodes[a + b].parent = 0;
            return a + b;
        }
        int ha = nodes[a].height, hb = nodes[b].height;
        if (ha > hb + 1 || (ha > hb && nodes[b].len && nodes[b].len < width / 2)) {
            push(a);
            int r = join(nodes[a].c[1], b);
            return balance(a, nodes[a].c[0], r);
        }
        if (hb > ha + 1 || (ha < hb && nodes[a].len && nodes[a].len < width / 2)) {
            push(b);
            int l = join(a, nodes[b].c[0]);
            return balance(b, l, nodes[b].c[1]);
        }
        if (ha == 1 && hb == 1 && (nodes[a].len < width / 2 || nodes[b].len < width / 2)) {
            int u = nodes[a].len, v = nodes[b].len;
            int i = u < v ? a : b, j = u < v ? b : a;
            if (u + v <= width) {
                shift(i, j, nodes[i].len, i == a);
                release(i);
                nodes[j].parent = 0;
                return j;
            }
            shift(j, i, (u + v) / 2 - nodes[i].len, j == a);
        }
        return bind(allocate(), a, b);
    }

    pair<int, int> split(int v, int edge, int *last = nullptr) {
        int i = owner[v], p = nodes[i].parent, a, b;
        if (!i) {
            a = leaf(&edge, 1);
            b = leaf(&v, 1);
        } else {
            int j = 0;
            while (blocks[i >> 1].a[j] != v) ++j;
            int x = j + (edge >= 0), y = nodes[i].len - j - (edge < 0);
            if (x && y) {
                int z = allocate(true);
                auto &t = nodes[z];
                t.height = 1;
                t.count = t.parent = t.len = 0;
                t.sum = 0;
                t.lazy = nodes[i].lazy;
                if (x < y) {
                    a = z;
                    b = i;
                    shift(b, a, j, false);
                } else {
                    a = i;
                    b = z;
                    shift(a, b, y, true);
                }
            } else {
                a = x ? i : 0;
                b = y ? i : 0;
            }
            nodes[i].parent = 0;
            if (edge >= 0) {
                blocks[a >> 1].a[nodes[a].len++] = edge;
                owner[edge] = a;
            } else if (x < y) {
                int *q = blocks[b >> 1].a;
                copy(q + 1, q + nodes[b].len, q);
                --nodes[b].len;
            } else --nodes[i].len;
            if (!x && !y) release(i);
        }
        while (p) {
            int next = nodes[p].parent;
            U lazy = nodes[p].lazy;
            bool left = nodes[p].c[0] == i;
            int other = nodes[p].c[left];
            int &x = left ? b : a;
            if (nodes[x].height > 1 && abs(nodes[other].height - nodes[x].height) <= 1)
                x = left ? bind(p, x, other) : bind(p, other, x);
            else {
                release(p);
                x = left ? join(x, other) : join(other, x);
            }
            if (lazy) {
                apply(a, lazy);
                apply(b, lazy);
            }
            i = p;
            p = next;
        }
        if (last) *last = i;
        return {a, b};
    }

    struct Prefix { int count, root; U sum; };

    template<bool Add>
    Prefix prefix(int id, U delta) {
        int v = owner[id];
        auto &t = nodes[v];
        int count = 0;
        U sum = 0;
        for (int j = 0; blocks[v >> 1].a[j] != id; ++j) {
            int u = blocks[v >> 1].a[j];
            count += u < n;
            if constexpr (Add) value[min(u, n)] += delta;
            else sum += value[min(u, n)];
        }
        if constexpr (Add) {
            value[n] = 0;
            t.sum += count * delta;
        } else sum += count * t.lazy;
        return {count, v, sum};
    }

    template<bool Add>
    void rise(Prefix &x, int p, U delta) {
        auto &u = nodes[p];
        int a = u.c[0];
        if (a != x.root) {
            x.count += nodes[a].count;
            if constexpr (Add) apply(a, delta);
            else x.sum += nodes[a].sum;
        }
        if constexpr (Add) u.sum += x.count * delta;
        else x.sum += x.count * u.lazy;
        x.root = p;
    }

    template<bool Add>
    Prefix interval(int a, int b, U delta) {
        auto x = prefix<Add>(a, delta), y = prefix<Add>(b, -delta);
        while (nodes[x.root].parent && nodes[y.root].parent && x.root != y.root) {
            rise<Add>(x, nodes[x.root].parent, delta);
            rise<Add>(y, nodes[y.root].parent, -delta);
        }
        if (x.root != y.root) {
            while (nodes[x.root].parent) rise<Add>(x, nodes[x.root].parent, delta);
            while (nodes[y.root].parent) rise<Add>(y, nodes[y.root].parent, -delta);
        }
        x.sum -= y.sum;
        x.count -= y.count;
        while (nodes[x.root].parent) {
            x.root = nodes[x.root].parent;
            if constexpr (Add) nodes[x.root].sum += x.count * delta;
            else x.sum += nodes[x.root].lazy * x.count;
        }
        assert(x.count);
        return x;
    }
};

#endif

/**
 * @brief 動的な木の部分木加算・部分木和(Euler Tour Tree)
 */
