#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_FENWICK_TREE_2D_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_FENWICK_TREE_2D_CPP

using std::vector;

template<class T, class Coord = int>
struct FenwickTree2D {
    vector<std::pair<Coord, Coord>> points;

    int add_point(Coord x, Coord y) {
        assert(!built);
        points.push_back({x, y});
        return (int)points.size() - 1;
    }

private:
    using U = unsigned long long;

    template<class Key>
    static constexpr bool indexed = std::is_integral_v<Key> && sizeof(Key) <= sizeof(U);

    template<class Key>
    struct Index {
        std::size_t base = 0, bucket = 0;
        int size = 0, shift = 0;
        std::conditional_t<indexed<Key>, Key, int> low{}, high{};
    };

    using Row = Index<int>;

    template<class X>
    struct Entry {
        X first;
        Coord second;
        T w;
    };

    vector<Row> rows;
    vector<Coord> coords;
    Index<Coord> x_index, y_index;
    vector<int> keys;
    vector<int> bucket_start, updates;
    vector<T> bit;
    vector<int> path;
    vector<std::size_t> large_offsets;
    std::size_t update_capacity = 0;
    bool built = false;

    template<class Key>
    void build_index(Index<Key>& row, const vector<Key>& v) {
        if constexpr (indexed<Key>) {
            int n = row.size;
            auto first = v.begin() + row.base;
            row.low = *first;
            row.high = first[n - 1];
            if (n == 1) return;
            if (bucket_start.empty()) {
                bucket_start.reserve(keys.size() + coords.size() + rows.size() + 1);
            }
            row.bucket = bucket_start.size();
            U span = U(row.high) - U(row.low);
            while ((span >> row.shift) >= U(n)) ++row.shift;
            std::size_t groups = (span >> row.shift) + 1;
            bucket_start.resize(bucket_start.size() + groups + 1);
            int* offsets = bucket_start.data() + row.bucket;
            for (int i = 0; i < n; ++i) ++offsets[((U(first[i]) - U(row.low)) >> row.shift) + 1];
            for (std::size_t i = 1; i <= groups; ++i) offsets[i] += offsets[i - 1];
        }
    }

    template<class Key>
    int rank(const Index<Key>& row, const vector<Key>& v, Key x) const {
        int l = 0, r = row.size;
        if (!r) return 0;
        auto first = v.begin() + row.base;
        if constexpr (indexed<Key>) {
            if (x <= row.low) return 0;
            if (row.high < x) return r;
            auto bucket = row.bucket + ((U(x) - U(row.low)) >> row.shift);
            l = bucket_start[bucket];
            r = bucket_start[bucket + 1];
        }
        return (int)(std::lower_bound(first + l, first + r, x) - first);
    }

    int x_rank(Coord x) const { return rank(x_index, coords, x); }
    int y_rank(Coord y) const { return rank(y_index, coords, y); }
    int rank(int id, int y) const { return rank(rows[id], keys, y); }

    template<bool Weighted, bool ByPair, class P>
    static int merge_unique(vector<P>& a, const vector<P>& b, int i, int p, int j, int q, int* alias = nullptr) {
        auto less = [](const P& x, const P& y) {
            if constexpr (ByPair) {
                if (x.first != y.first) return x.first < y.first;
            }
            return x.second < y.second;
        };
        int h = i;
        while (i < p && j < q) {
            if (less(b[i], b[j])) a[h] = b[i++];
            else if (less(b[j], b[i])) a[h] = b[j++];
            else {
                a[h] = b[i++];
                if constexpr (Weighted) a[h].w += b[j].w;
                if constexpr (!ByPair) alias[b[j].first] = -1 - a[h].first;
                ++j;
            }
            ++h;
        }
        while (i < p) a[h++] = b[i++];
        while (j < q) a[h++] = b[j++];
        return h;
    }

    template<bool Weighted, class P>
    static int sort_points(int l, int r, vector<P>& a, vector<P>& b) {
        if (r - l == 1) return r;
        int m = l + (r - l) / 2;
        int p = sort_points<Weighted>(l, m, b, a);
        int q = sort_points<Weighted>(m, r, b, a);
        return merge_unique<Weighted, true>(a, b, l, p, m, q);
    }

    template<bool Weighted, class P>
    int merge_rows(int l, int r, vector<P>& a, vector<P>& b, const int* start, int* alias) {
        int h = start[r];
        if (r - l > 1) {
            int d = 1;
            while (d < (r - l) - d) d *= 2;
            int m = l + d;
            int p = merge_rows<Weighted>(l, m, b, a, start, alias);
            int q = merge_rows<Weighted>(m, r, b, a, start, alias);
            h = merge_unique<Weighted, false>(a, b, start[l], p, start[m], q, alias);
        }
        if (l == (r & (r - 1))) {
            auto base = keys.size();
            for (int i = start[l]; i < h; ++i) {
                keys.push_back(a[i].first);
                if constexpr (Weighted) bit.push_back(a[i].w);
            }
            if constexpr (Weighted) {
                for (int k = 0; k < h - start[l]; ++k) {
                    int j = k | (k + 1);
                    if (j < h - start[l]) bit[base + j] += bit[base + k];
                }
            }
            rows[r].base = base;
            rows[r].size = h - start[l];
        }
        return h;
    }

    template<bool Weighted>
    void build_impl(const vector<T>& w) {
        assert(!built && w.size() <= points.size());
        built = true;
        using Point = std::conditional_t<Weighted, Entry<Coord>, std::pair<Coord, Coord>>;
        vector<Point> a;
        if constexpr (Weighted) {
            a.reserve(points.size());
            for (int i = 0; i < (int)points.size(); ++i) {
                const auto& [x, y] = points[i];
                a.push_back({x, y, i < (int)w.size() ? w[i] : T(0)});
            }
        } else a = points;
        if (a.empty()) {
            rows.resize(1);
            return;
        }
        auto b = a;
        int n = sort_points<Weighted>(0, (int)a.size(), a, b);
        using Ranked = std::conditional_t<Weighted, Entry<int>, std::pair<int, Coord>>;
        vector<Ranked> order, tmp;
        if constexpr (std::is_same_v<Point, Ranked>) {
            b.clear();
            order.swap(b);
        }
        vector<int> work(2 * std::size_t(n) + 1);
        int* start = work.data();
        int* alias = start + n + 1;
        int m = 0;
        order.reserve(n);
        coords.reserve(2 * std::size_t(n));
        for (int i = 0; i < n; ++i) {
            if (coords.empty() || coords.back() != a[i].first) {
                start[m++] = i;
                coords.push_back(a[i].first);
            }
            if constexpr (Weighted) order.push_back({i, a[i].second, a[i].w});
            else order.emplace_back(i, a[i].second);
        }
        start[m] = n;
        if constexpr (std::is_same_v<Point, Ranked>) tmp.swap(a);
        vector<Point>().swap(a);
        vector<Point>().swap(b);
        tmp = order;
        rows.resize(std::size_t(m) + 1);
        for (std::size_t i = 1; i < rows.size(); ++i) update_capacity += start[i] - start[i & (i - 1)];
        keys.reserve(update_capacity);
        if constexpr (Weighted) bit.reserve(update_capacity);
        int size = merge_rows<Weighted>(0, m, order, tmp, start, alias);
        for (int i = 0; i < size; ++i) {
            alias[order[i].first] = i;
            coords.push_back(order[i].second);
        }
        for (int i = 0; i < n; ++i) if (alias[i] < 0) alias[i] = alias[-1 - alias[i]];
        for (int& k : keys) k = alias[k];
        x_index.size = m;
        y_index.base = m;
        y_index.size = size;
        build_index(x_index, coords);
        build_index(y_index, coords);
        for (int i = 0; i < m; ++i) build_index(rows[i + 1], keys);
        if constexpr (!Weighted) bit.resize(keys.size(), T(0));
        update_capacity += n;
    }

    void increment(const Row& row, int i, const T& w) {
        T* p = bit.data() + row.base;
        for (; i < row.size; i |= i + 1) p[i] += w;
    }

    T range(int i, int l, int r) const {
        auto base = rows[i].base;
        int d = rank(i, l), u = rank(i, r);
        T pos = 0, neg = 0;
        for (; u > d; u -= u & -u) pos += bit[base + u - 1];
        for (; d > u; d -= d & -d) neg += bit[base + d - 1];
        return pos - neg;
    }

public:
    void build() { build_impl<false>({}); }

    void build(const vector<T>& initial_weights) {
        if (initial_weights.empty()) build();
        else build_impl<true>(initial_weights);
    }

    void prepare_updates() {
        assert(built && path.empty());
        vector<int> head(y_index.size, -1);
        path.resize(points.size());
        for (int id = 0; id < (int)points.size(); ++id) {
            int yi = y_rank(points[id].second);
            path[id] = head[yi];
            head[yi] = id;
        }
        vector<int> cursor(rows.size(), -1), last(rows.size(), -1);
        updates.reserve(update_capacity);
        for (int yi = 0; yi < y_index.size; ++yi) {
            for (int id = head[yi], next; id >= 0; id = next) {
                next = path[id];
                int row = x_rank(points[id].first) + 1;
                if (last[row] >= 0 && points[last[row]].second == coords[y_index.base + yi]) {
                    path[id] = path[last[row]];
                    continue;
                }
                last[row] = id;
                if (updates.size() <= std::numeric_limits<int>::max()) {
                    path[id] = (int)updates.size();
                } else {
                    path[id] = -1 - (int)large_offsets.size();
                    large_offsets.push_back(updates.size());
                }
                updates.push_back(row);
                for (unsigned i = row; i < rows.size(); i += i & -i) {
                    int& k = cursor[i];
                    if (k < 0 || keys[rows[i].base + k] != yi) ++k;
                    assert(k < rows[i].size && keys[rows[i].base + k] == yi);
                    updates.push_back(k);
                }
            }
        }
    }

    void add(int id, T w) {
        assert(0 <= id && id < (int)path.size());
        int p = path[id];
        std::size_t offset = p < 0 ? large_offsets[-1 - p] : p;
        int row = updates[offset++];
        for (unsigned i = row; i < rows.size(); i += i & -i) increment(rows[i], updates[offset++], w);
    }

    void add(Coord x, Coord y, T w) {
        assert(built);
        int xi = x_rank(x);
        assert(xi < x_index.size && coords[xi] == x);
        int yi = y_rank(y);
        assert(yi < y_index.size && coords[y_index.base + yi] == y);
        for (unsigned i = unsigned(xi) + 1; i < rows.size(); i += i & -i) {
            int k = rank(i, yi);
            assert(k < rows[i].size && keys[rows[i].base + k] == yi);
            increment(rows[i], k, w);
        }
    }

    T sum(Coord x, Coord y) const {
        assert(built);
        T ans = 0;
        int yi = y_rank(y);
        for (int i = x_rank(x); i > 0; i -= i & -i) {
            for (int j = rank(i, yi); j > 0; j -= j & -j) ans += bit[rows[i].base + j - 1];
        }
        return ans;
    }

    T sum(Coord l, Coord d, Coord r, Coord u) const {
        assert(built && l <= r && d <= u);
        if (l == r || d == u) return T(0);
        int a = x_rank(l), b = x_rank(r);
        T pos = 0, neg = 0;
        int di = y_rank(d), ui = y_rank(u);
        for (; b > a; b -= b & -b) pos += range(b, di, ui);
        for (; a > b; a -= a & -a) neg += range(a, di, ui);
        return pos - neg;
    }
};

/**
 * @brief 2次元Fenwick Tree(2D BIT)
 */

#endif
