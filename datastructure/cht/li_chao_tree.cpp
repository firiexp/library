#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_LI_CHAO_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_LI_CHAO_TREE_CPP

#include "../../util/basic/coordinate_compression.cpp"

template<class T, bool get_max = false>
struct LiChaoTree {
    struct Line {
        T a, b;
        int id;
        Line(T a = 0, T b = 0, int id = -1) : a(a), b(b), id(id) {}
        T get(T x) const { return a * x + b; }
        static bool better(const pair<T, int> &x, const pair<T, int> &y) {
            if (x.first < y.first) return !get_max;
            if (y.first < x.first) return get_max;
            return x.second < y.second;
        }
        bool right(const Line &other) const {
            return get_max ? other.a < a : a < other.a;
        }
        bool better(const Line &other, T x) const {
            return better({get(x), id}, {other.get(x), other.id});
        }
    };

    CoordinateCompression<T, true> xs;
    vector<Line> seg;
    int n;
    int sz = 1;
    int next_id = 0;
    int empty_levels = 0;

    explicit LiChaoTree(vector<T> xs) : xs(std::move(xs)) {
        n = this->xs.size();
        if (n == 0) return;
        assert(n <= numeric_limits<int>::max() / 2 + 1);
        while (sz < n) sz *= 2, ++empty_levels;
        seg.resize(size_t(sz) + n);
    }

    int add_line(const T &a, const T &b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0 && next_id < numeric_limits<int>::max());
        ++next_id;
        if (n == 0) return id;
        add_line_node(1, 0, sz, Line(a, b, id));
        return id;
    }

    int add_segment(T a, T b, T l, T r, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0 && next_id < numeric_limits<int>::max());
        ++next_id;
        if (n == 0 || l >= r) return id;
        const T &first = xs.value(0), &last = xs.value(n - 1);
        if (last < l || !(first < r)) return id;
        int L = l <= first ? 0 : xs.lower_bound(l);
        int R = last < r ? n : xs.lower_bound(r);
        if (!L && R == n) {
            add_line_node(1, 0, sz, Line(a, b, id));
            return id;
        }
        if (L >= R) return id;
        Line x(a, b, id);
        if (L + 1 == R) add_line_node(sz + L, L, R, x);
        else {
            int h = floor_log(L ^ (R - 1));
            int m = ((L >> h) + 1) << h;
            insert<false>(L, m, x);
            insert<true>(m, R, x);
        }
        return id;
    }

    T query(T x) const {
        return query_with_id(x).first;
    }

    pair<T, int> query_with_id(T x) const {
        int i = xs.index(x);
        if (i == -1) return {get_max ? -INF<T> : INF<T>, -1};
        pair<T, int> best{T(0), -1};
        for (int k = (sz + i) >> empty_levels; k != 0; k >>= 1) {
            if (seg[k].id == -1) continue;
            auto value = make_pair(seg[k].get(x), seg[k].id);
            if (best.second == -1 || Line::better(value, best)) best = value;
        }
        if (best.second == -1) return {get_max ? -INF<T> : INF<T>, -1};
        return best;
    }

private:
    void add_line_node(int k, int l, int r, Line x) {
        while (true) {
            if (seg[k].id == -1) {
                seg[k] = x;
                while ((k >> 1) >= (sz >> empty_levels)) --empty_levels;
                return;
            }
            bool lef = x.better(seg[k], xs.value(l));
            if (r - l == 1) {
                if (lef) seg[k] = x;
                return;
            }
            int m = l + (r - l) / 2;
            bool mid = x.better(seg[k], xs.value(min(m, n - 1)));
            if (mid) swap(seg[k], x);
            if (lef != mid) {
                k *= 2;
                r = m;
            } else {
                if (!x.better(seg[k], xs.value(min(r - 1, n - 1)))) return;
                k = k * 2 + 1;
                l = m;
            }
        }
    }

    static int floor_log(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return numeric_limits<unsigned>::digits - 1 - __builtin_clz(x);
#else
        int h = 0;
        while (x >>= 1) ++h;
        return h;
#endif
    }

    template<bool prefix>
    void insert(int a, int b, const Line &x) {
        while (a < b) {
            int h = floor_log(b - a), w = 1 << h;
            int l = prefix ? a : b - w;
            int k = (sz + l) >> h;
            const Line &y = seg[k >> 1];
            if (y.id != -1 && !x.better(y, xs[x.right(y) ? b - 1 : a])) return;
            add_line_node(k, l, l + w, x);
            if (prefix) a += w;
            else b -= w;
        }
    }
};

template<class T, bool get_max = false>
struct OnlineLiChaoTree {
    using Line = typename LiChaoTree<T, get_max>::Line;

    struct Node : Line {
        int child[2] = {-1, -1}, partial = -1;
        explicit Node(const Line &x) : Line(x) {}
    };

    struct Segment : Line { int refs; T l, r; };

    T low, high;
    int root = -1, next_id = 0;
    vector<Node> nodes;
    vector<Segment> pending;
    int free_head = -1;

    explicit OnlineLiChaoTree(T low, T high) : low(low), high(high) {
        assert(low < high);
    }

    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0 && next_id < numeric_limits<int>::max());
        ++next_id;
        root = add_full(root, low, high, Line(a, b, id));
        return id;
    }

    int add_segment(T a, T b, T l, T r, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0 && next_id < numeric_limits<int>::max());
        ++next_id;
        l = max(l, low);
        r = min(r, high);
        int index = -1;
        if (l < r) root = insert(root, low, high, {{a, b, id}, 1, l, r}, index);
        return id;
    }

    T query(T x) const {
        return query_with_id(x).first;
    }

    pair<T, int> query_with_id(T x) const {
        assert(low <= x && x < high);
        pair<T, int> best{get_max ? -INF<T> : INF<T>, -1};
        auto update = [&](const Line &line) {
            auto value = make_pair(line.get(x), line.id);
            if (best.second == -1 || Line::better(value, best)) best = value;
        };
        int t = root;
        T l = low, r = high;
        while (t != -1) {
            const Node &node = nodes[t];
            if (node.id != -1) update(node);
            if (node.partial != -1) {
                const auto &s = pending[node.partial];
                if (s.l <= x && x < s.r) update(s);
            }
            T m = middle(l, r);
            bool d = x >= m;
            t = node.child[d];
            l = d ? m : l;
            r = d ? r : m;
        }
        return best;
    }

private:
    static T middle(T l, T r) {
#if defined(__SIZEOF_INT128__)
        if constexpr (is_same_v<T, __int128_t>) return l + T((__uint128_t(r) - __uint128_t(l)) / 2);
#endif
        if constexpr (is_integral_v<T> && is_signed_v<T>) {
            using U = make_unsigned_t<T>;
            U width = U(r) - U(l);
            return l + T(width / 2);
        } else return l + (r - l) / 2;
    }

    int create(const Line &x) {
        assert(nodes.size() < size_t(numeric_limits<int>::max()));
        nodes.emplace_back(x);
        return (int)nodes.size() - 1;
    }

    int add_full(int t, T l, T r, Line x) {
        if (t == -1) return create(x);
        int cur = t;
        T first = l;
        while (true) {
            Line &y = nodes[cur];
            if (y.id == -1) {
                y = x;
                break;
            }
            T m = middle(l, r);
            if (x.better(y, m)) {
                swap(x, y);
                first = l;
            }
            bool d = x.right(y);
            if (l == m || !x.better(y, d ? r - 1 : first)) break;
            int next = nodes[cur].child[d];
            if (next == -1) {
                int v = create(x);
                nodes[cur].child[d] = v;
                break;
            }
            cur = next;
            if (d) l = m, first = m + 1;
            else r = m;
        }
        return t;
    }

    void keep(int &slot, const Segment &x, int &index) {
        assert(slot == -1 || pending[slot].refs > 0);
        if (slot != -1 && --pending[slot].refs == 0) {
            pending[slot].refs = free_head;
            free_head = slot;
        }
        if (index != -1) {
            assert(pending[index].refs == 1);
            ++pending[index].refs;
        } else if (free_head != -1) {
            index = free_head;
            free_head = pending[index].refs;
            pending[index] = x;
        } else {
            index = pending.size();
            pending.push_back(x);
        }
        slot = index;
    }

    int insert(int t, T l, T r, const Segment &x, int &index) {
        if (x.l <= l && r <= x.r) return add_full(t, l, r, x);
        T a = max(x.l, l), b = min(x.r, r);
        if (t == -1) t = create(Line());
        int cur = t;
        while (true) {
            const Node &y = nodes[cur];
            if (y.id != -1 && !x.better(y, x.right(y) ? b - 1 : a)) break;
            bool store = y.partial == -1;
            if (!store) {
                const auto &s = pending[y.partial];
                if (s.l <= a && b <= s.r && !x.better(s, x.right(s) ? b - 1 : a)) break;
                T lo = max(l, s.l), hi = min(r, s.r);
                store = a <= lo && hi <= b && !s.better(x, s.right(x) ? hi - 1 : lo);
            }
            if (store) {
                keep(nodes[cur].partial, x, index);
                break;
            }
            T m = middle(l, r);
            if (a < m && m < b) {
                if (b == r) {
                    int v = add_full(y.child[1], m, r, x);
                    nodes[cur].child[1] = v;
                    b = m;
                } else {
                    int v = a == l ? add_full(y.child[0], l, m, x) : insert(y.child[0], l, m, x, index);
                    nodes[cur].child[0] = v;
                    a = m;
                }
            }
            bool d = m <= a;
            if (d) l = m;
            else r = m;
            int next = nodes[cur].child[d];
            if (l == a && b == r) {
                int v = add_full(next, l, r, x);
                nodes[cur].child[d] = v;
                break;
            }
            if (next == -1) {
                next = create(Line());
                nodes[cur].child[d] = next;
            }
            cur = next;
        }
        return t;
    }
};

#endif

/**
 * @brief Li Chao Tree
 */
