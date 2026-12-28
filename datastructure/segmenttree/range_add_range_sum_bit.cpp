#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_RANGE_ADD_RANGE_SUM_BIT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_RANGE_ADD_RANGE_SUM_BIT_CPP

template<class T>
class RangeAddRangeSumBIT {
    struct Node {
        T slope = T(0), intercept = T(0), offset = T(0);

        void append(const Node &x) {
            slope += x.slope;
            intercept += x.intercept;
            offset += x.offset;
        }

        T sum(int k) const { return slope * triangle(k) + intercept * k - offset; }
    };
    vector<Node> tree;

    static long long triangle(int k) { return 1LL * k * (k - 1) / 2; }

    template<bool Linear>
    void add_range(int l, int r, T a, T b) {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return;
        T start = b * l;
        if constexpr (Linear) start = a * triangle(l) + start;
        for (; l < r; l |= l + 1) {
            if constexpr (Linear) tree[l].slope += a;
            tree[l].intercept += b;
            tree[l].offset += start;
        }
        if (r == size()) return;
        T end = b * r;
        if constexpr (Linear) end = a * triangle(r) + end;
        end = T(0) - end;
        T neg_a = T(0) - a, neg_b = T(0) - b;
        l = min(l, size());
        for (; r < l; r |= r + 1) {
            if constexpr (Linear) tree[r].slope += neg_a;
            tree[r].intercept += neg_b;
            tree[r].offset += end;
        }
        T delta = start + end;
        for (; l < size(); l |= l + 1) tree[l].offset += delta;
    }

public:
    explicit RangeAddRangeSumBIT(int n) : tree((assert(n >= 0), n)) {}

    explicit RangeAddRangeSumBIT(const vector<T> &values) : tree(values.size()) {
        assert(values.size() <= size_t(numeric_limits<int>::max()));
        for (int i = 0; i < size(); ++i) {
            T delta = values[i] - (i ? values[i - 1] : T(0));
            tree[i].intercept = delta;
            tree[i].offset = delta * i;
        }
        for (int i = 0; i < size(); ++i) {
            int j = i | (i + 1);
            if (j < size()) {
                tree[j].intercept += tree[i].intercept;
                tree[j].offset += tree[i].offset;
            }
        }
    }

    int size() const { return int(tree.size()); }

    T get(int k) const {
        assert(0 <= k && k < size());
        T a = T(0), b = T(0);
        for (int i = k + 1; i; i &= i - 1) {
            a += tree[i - 1].slope;
            b += tree[i - 1].intercept;
        }
        return a * k + b;
    }

    T operator[](int k) const { return get(k); }

    void set(int k, T x) {
        assert(0 <= k && k < size());
        add(k, k + 1, x - get(k));
    }

    void add(int l, int r, T x) { add_range<false>(l, r, T(0), x); }

    void add(int l, int r, T a, T b) { add_range<true>(l, r, a, b); }

    T sum(int r) const {
        assert(0 <= r && r <= size());
        Node v;
        for (int i = r; i; i &= i - 1) v.append(tree[i - 1]);
        return v.sum(r);
    }

    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return T(0);
        Node a, b;
        int i = l, j = r;
        for (; i && j; i &= i - 1, j &= j - 1) {
            a.append(tree[i - 1]);
            b.append(tree[j - 1]);
        }
        for (; i; i &= i - 1) a.append(tree[i - 1]);
        for (; j; j &= j - 1) b.append(tree[j - 1]);
        return b.sum(r) - a.sum(l);
    }
};

#endif

/**
 * @brief 一次関数加算・区間和BIT
 */
