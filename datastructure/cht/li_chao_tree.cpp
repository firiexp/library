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
        bool better(const Line &other, T x) const {
            return make_pair(get(x), id) < make_pair(other.get(x), other.id);
        }
    };

    CoordinateCompression<T, true> xs;
    vector<Line> seg;
    int n;
    int sz = 1;
    int next_id = 0;
    int empty_levels = 0;

    explicit LiChaoTree(vector<T> xs) : xs(move(xs)) {
        n = this->xs.size();
        if (n == 0) return;
        while (sz < n) sz *= 2, ++empty_levels;
        seg.assign(2 * sz, Line());
    }

    int add_line(const T &a, const T &b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        if (n == 0) return id;
        add_line_node(1, 0, sz, Line(get_max ? -a : a, get_max ? -b : b, id));
        return id;
    }

    int add_segment(T a, T b, T l, T r, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        if (n == 0 || l >= r) return id;
        if (get_max) a = -a, b = -b;
        if (l <= xs.value(0) && xs.value(n - 1) < r) {
            add_line_node(1, 0, sz, Line(a, b, id));
            return id;
        }
        int L = xs.lower_bound(l);
        int R = xs.lower_bound(r);
        if (L >= R) return id;
        Line line(a, b, id);
        L += sz;
        R += sz;
        for (int width = 1; L < R; L /= 2, R /= 2, width *= 2) {
            if (L & 1) {
                int start = L * width - sz;
                add_line_node(L++, start, start + width, line);
            }
            if (R & 1) {
                --R;
                int start = R * width - sz;
                add_line_node(R, start, start + width, line);
            }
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
            if (best.second == -1 || value < best) best = value;
        }
        if (best.second == -1) return {get_max ? -INF<T> : INF<T>, -1};
        if (get_max) best.first = -best.first;
        return best;
    }

private:
    void add_line_node(int k, int l, int r, Line x) {
        while (true) {
            if (seg[k].id == -1) {
                seg[k] = x;
                while (k >= (2 * sz >> empty_levels)) --empty_levels;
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
};

template<class T, bool get_max = false>
struct OnlineLiChaoTree {
    struct Line {
        T a, b;
        int id;
        Line(T a = 0, T b = 0, int id = -1) : a(a), b(b), id(id) {}
        T get(T x) const { return a * x + b; }
        bool better(const Line &other, T x) const {
            return make_pair(get(x), id) < make_pair(other.get(x), other.id);
        }
    };

    struct Node {
        Line line;
        int l, r;
        explicit Node(const Line &line) : line(line), l(-1), r(-1) {}
    };

    T low, high;
    int root;
    int next_id = 0;
    deque<Node> nodes;

    explicit OnlineLiChaoTree(T low, T high) : low(low), high(high), root(-1) {}

    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        if (get_max) a = -a, b = -b;
        add_line(root, low, high, Line(a, b, id));
        return id;
    }

    int add_segment(T a, T b, T l, T r, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        if (l >= r) return id;
        if (get_max) a = -a, b = -b;
        if (l < high && low < r) add_segment(root, low, high, l, r, Line(a, b, id));
        return id;
    }

    T query(T x) const {
        return query_with_id(x).first;
    }

    pair<T, int> query_with_id(T x) const {
        auto ret = query(root, low, high, x);
        if (get_max) ret.first = -ret.first;
        return ret;
    }

private:
    int new_node(const Line &line) {
        nodes.emplace_back(line);
        return (int)nodes.size() - 1;
    }

    void add_line(int &t, T l, T r, Line x) {
        if (t == -1) {
            t = new_node(x);
            return;
        }
        Node &node = nodes[t];
        if (node.line.id == -1) {
            node.line = x;
            return;
        }
        T m = l + (r - l) / 2;
        bool lef = x.better(node.line, l);
        bool mid = x.better(node.line, m);
        if (mid) swap(node.line, x);
        if (r - l == 1) return;
        if (lef != mid) add_line(node.l, l, m, x);
        else if (x.better(node.line, r - 1)) add_line(node.r, m, r, x);
    }

    void add_full(int &t, T l, T r, const Line &x) {
        if (t == -1) {
            t = new_node(x);
            return;
        }
        Line &y = nodes[t].line;
        if (y.id == -1 || x.a == y.a) {
            if (y.id == -1 || x.b < y.b || (x.b == y.b && x.id < y.id)) y = x;
            return;
        }
        add_line(t, l, r, x);
    }

    int build_segment(T l, T r, T a, T b, const Line &x) {
        if (a <= l && r <= b) return new_node(x);
        int t = new_node(Line());
        T m = l + (r - l) / 2;
        if (a < m) nodes[t].l = build_segment(l, m, a, b, x);
        if (m < b) nodes[t].r = build_segment(m, r, a, b, x);
        return t;
    }

    void add_segment(int &t, T l, T r, T a, T b, const Line &x) {
        int *link = &t;
        while (l < a || b < r) {
            if (*link == -1) {
                *link = build_segment(l, r, a, b, x);
                return;
            } else {
                const Line &y = nodes[*link].line;
                if (y.id != -1) {
                    T end = x.a < y.a ? min(r, b) - 1 : max(l, a);
                    if (!x.better(y, end)) return;
                }
            }
            Node &node = nodes[*link];
            T m = l + (r - l) / 2;
            if (b <= m) {
                link = &node.l;
                r = m;
            } else if (m <= a) {
                link = &node.r;
                l = m;
            } else if (r <= b) {
                add_full(node.r, m, r, x);
                link = &node.l;
                r = m;
            } else {
                if (a <= l) add_full(node.l, l, m, x);
                else add_segment(node.l, l, m, a, b, x);
                link = &node.r;
                l = m;
            }
        }
        add_full(*link, l, r, x);
    }

    pair<T, int> query(int t, T l, T r, T x) const {
        pair<T, int> ret{INF<T>, -1};
        while (t != -1) {
            const Node &node = nodes[t];
            if (node.line.id != -1) {
                auto value = make_pair(node.line.get(x), node.line.id);
                if (ret.second == -1 || value < ret) ret = value;
            }
            if (r - l == 1) break;
            T m = l + (r - l) / 2;
            if (x < m) {
                t = node.l;
                r = m;
            } else {
                t = node.r;
                l = m;
            }
        }
        return ret;
    }
};

#endif

/**
 * @brief Li Chao Tree
 */
