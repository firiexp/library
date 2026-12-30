#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_FENWICK_TREE_2D_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_FENWICK_TREE_2D_CPP

#include "../../util/internal/simd.cpp"

using std::vector;

#if FIRIEXP_HAS_X86_SIMD
#define FIRIEXP_FEN2_FN __attribute__((always_inline))
#else
#define FIRIEXP_FEN2_FN
#endif

template<class T, class Coord = int>
struct FenwickTree2D {
    vector<std::pair<Coord, Coord>> points;

    int add_point(Coord x, Coord y) {
        assert(!built && points.size() < std::size_t(std::numeric_limits<int>::max()));
        points.push_back({x, y});
        return (int)points.size() - 1;
    }

private:
    using U = unsigned long long;
    static_assert(std::numeric_limits<unsigned>::digits >= 32);

    inline static constexpr bool indexed = std::is_integral_v<Coord> && std::numeric_limits<Coord>::is_bounded &&
                                           sizeof(Coord) <= sizeof(U) && std::numeric_limits<unsigned char>::digits == 8;

    struct Index {
        vector<Coord> keys;
        vector<int> bucket;
        int shift = 0;

        void build() {
            if constexpr (indexed) {
                U low = keys.front(), span = U(keys.back()) - low;
                if (span == keys.size() - 1) return;
                if (span >= 4ULL * keys.size()) {
                    while ((span >> shift) >= keys.size()) ++shift;
                }
                bucket.resize((span >> shift) + 2);
                for (Coord x : keys) ++bucket[((U(x) - low) >> shift) + 1];
                for (std::size_t i = 1; i < bucket.size(); ++i) bucket[i] += bucket[i - 1];
            }
        }

        int rank(Coord x) const {
            int l = 0, r = keys.size();
            if (!r || !(keys.front() < x)) return 0;
            if (keys.back() < x) return r;
            if constexpr (indexed) {
                U k = U(x) - U(keys.front());
                if (!shift) return bucket.empty() ? int(k) : bucket[k];
                k >>= shift;
                l = bucket[k];
                r = bucket[k + 1];
            }
            int len = r - l;
            if (!len) return l;
            while (len > 1) {
                int half = len / 2;
                l += keys[l + half - 1] < x ? half : 0;
                len -= half;
            }
            return l + (keys[l] < x);
        }
    };

    struct Row {
        std::size_t base;
        unsigned first;
        unsigned size : std::numeric_limits<int>::digits, linear : 1;
    };

    struct Block {
        int before[2];
        unsigned bits[2];

        FIRIEXP_FEN2_FN int rank(int side, int i) const {
            unsigned mask = bits[side] & ((1U << (i & 31)) - 1);
            mask -= (mask >> 1) & 0x55555555U;
            mask = (mask & 0x33333333U) + ((mask >> 2) & 0x33333333U);
            return before[side] + (((mask + (mask >> 4)) & 0x0f0f0f0fU) * 0x01010101U >> 24 & 255);
        }
    };

    struct Entry {
        Coord first, second;
        T w;
    };

    vector<Row> rows;
    Index xs, ys;
    vector<Block> blocks;
    int width = 0, top = 0;
    vector<int> updates;
    vector<T> bit;
    vector<std::size_t> path;
    std::size_t update_capacity = 0;
    bool built = false, transposed = false;

    bool use_y() const {
        constexpr int k = 128;
        if (points.size() < k) return false;
        vector<Coord> v;
        v.reserve(k);
        auto size = [&](bool y) {
            v.clear();
            for (int i = 0; i < k; ++i) {
                const auto &p = points[i * (points.size() / k)];
                v.push_back(y ? p.second : p.first);
            }
            std::sort(v.begin(), v.end());
            return std::unique(v.begin(), v.end()) - v.begin();
        };
        int x = size(false);
        return size(true) < x;
    }

    template<bool ByPair, class P>
    int merge_unique(vector<P>& a, const vector<P>& b, int l, int p, int m, int q) {
        auto less = [](const P& x, const P& y) {
            return ByPair && x.first != y.first ? x.first < y.first : x.second < y.second;
        };
        int h = l, i = l, j = m;
        while (true) {
            if (!ByPair && !((h - l) & 31)) blocks.push_back({{i - l, j - m}, {}});
            if (i == p && j == q) return h;
            bool left = j == q || (i < p && !less(b[j], b[i]));
            bool right = i == p || (j < q && !less(b[i], b[j]));
            a[h] = left ? b[i] : b[j];
            if constexpr (std::is_same_v<P, Entry>) {
                if (left && right) a[h].w += b[j].w;
            }
            if constexpr (!ByPair) {
                blocks.back().bits[0] |= unsigned(left) << ((h - l) & 31);
                blocks.back().bits[1] |= unsigned(right) << ((h - l) & 31);
            }
            i += left;
            j += right;
            ++h;
        }
    }

    template<class P>
    int sort_points(int l, int r, vector<P>& a, vector<P>& b) {
        if (r - l == 1) return r;
        int mid = l + (r - l) / 2;
        int p = sort_points(l, mid, b, a);
        int q = sort_points(mid, r, b, a);
        return merge_unique<true>(a, b, l, p, mid, q);
    }

    template<class P>
    int order(vector<P>& a, vector<P>& b) {
        if (!indexed || a.size() < 1024) return sort_points(0, int(a.size()), a, b);
        if constexpr (indexed) {
            for (int k = 0; k < 2 * int(sizeof(Coord)); ++k) {
                auto digit = [&](const P& p) {
                    U x = k < int(sizeof(Coord)) ? p.second : p.first;
                    return ((x - U(std::numeric_limits<Coord>::lowest())) >> (8 * (k % sizeof(Coord)))) & 255;
                };
                int pos[257]{};
                for (const auto &p : a) ++pos[digit(p) + 1];
                if (pos[digit(a[0]) + 1] == int(a.size())) continue;
                for (int i = 1; i < 256; ++i) pos[i] += pos[i - 1];
                for (const auto &p : a) b[pos[digit(p)]++] = p;
                a.swap(b);
            }
        }
        int count = 0;
        for (const auto &p : a) {
            if (count && a[count - 1].first == p.first && a[count - 1].second == p.second) {
                if constexpr (std::is_same_v<P, Entry>) a[count - 1].w += p.w;
            } else a[count++] = p;
        }
        return count;
    }

    template<class P>
    int merge_rows(int l, int r, vector<P>& a, vector<P>& b, const int* start) {
        int h = start[r];
        if (r - l > 1) {
            int d = 1;
            while (d < (r - l) - d) d *= 2;
            int m = l + d;
            int p = merge_rows(l, m, b, a, start);
            int q = merge_rows(m, r, b, a, start);
            auto &row = rows[m];
            int x = start[l], y = start[m];
            if (b[p - 1].second < b[y].second || b[q - 1].second < b[x].second) {
                row.linear = true;
                int offset = b[p - 1].second < b[y].second ? 0 : q - y;
                row.first = offset;
                std::copy(b.begin() + x, b.begin() + p, a.begin() + x + offset);
                std::copy(b.begin() + y, b.begin() + q, a.begin() + (offset ? x : p));
                h = p + (q - y);
            } else {
                assert(blocks.size() < ~0U);
                row.first = blocks.size();
                h = merge_unique<false>(a, b, x, p, y, q);
                if (h == p && h - x == q - y) {
                    blocks.resize(row.first);
                    row.linear = true;
                    row.first = ~0U;
                }
            }
        }
        if (l == (r & (r - 1))) {
            auto base = update_capacity;
            rows[r].base = base;
            int count = h - start[l];
            rows[r].size = count;
            update_capacity += count;
            if constexpr (std::is_same_v<P, Entry>) {
                for (int i = start[l]; i < h; ++i) bit.push_back(a[i].w);
                for (int k = 0; k < count; ++k) {
                    int j = k | (k + 1);
                    if (j < count) bit[base + j] += bit[base + k];
                }
            }
        }
        return h;
    }

    template<bool Weighted>
    void build_impl(const vector<T>& w) {
        assert(!built && w.size() <= points.size());
        built = true;
        using Point = std::conditional_t<Weighted, Entry, std::pair<Coord, Coord>>;
        vector<Point> a;
        if constexpr (Weighted) {
            a.reserve(points.size());
            for (int i = 0; i < (int)points.size(); ++i) {
                const auto& [x, y] = points[i];
                a.push_back({x, y, i < (int)w.size() ? w[i] : T(0)});
            }
        } else a = points;
        if (a.empty()) return;
        transposed = use_y();
        if (transposed) for (auto &point : a) std::swap(point.first, point.second);
        auto b = a;
        int n = order(a, b);
        vector<int> start;
        start.reserve(std::size_t(n) + 1);
        xs.keys.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (xs.keys.empty() || xs.keys.back() != a[i].first) {
                start.push_back(i);
                xs.keys.push_back(a[i].first);
            }
        }
        width = start.size();
        start.push_back(n);
        rows.resize(start.size());
        top = 1;
        int height = 1;
        while (top <= width / 2) top *= 2, ++height;
        std::size_t capacity = 0;
        for (std::size_t i = 1; i < rows.size(); ++i) capacity += start[i] - start[i & (i - 1)];
        if constexpr (Weighted) bit.reserve(capacity);
        blocks.reserve(width + U(n) * height / 32);
        std::copy_n(a.begin(), n, b.begin());
        int size = merge_rows(0, width, a, b, start.data());
        vector<Point>().swap(b);
        ys.keys.reserve(size);
        for (int i = 0; i < size; ++i) ys.keys.push_back(a[i].second);
        vector<Point>().swap(a);
        xs.build();
        ys.build();
        if constexpr (!Weighted) bit.resize(update_capacity, T(0));
        update_capacity = capacity + n;
    }

    void increment(const Row& row, int i, const T& w) {
        T* p = bit.data() + row.base;
        for (; i < int(row.size); i |= i + 1) p[i] += w;
    }

    T range(int i, int d, int u) const {
        auto base = rows[i].base;
        T pos(0), neg(0);
        for (; u > d; u -= u & -u) pos += bit[base + u - 1];
        for (; d > u; d -= d & -d) neg += bit[base + d - 1];
        return pos - neg;
    }

    FIRIEXP_FEN2_FN int project(int i, int side, int y) const {
        const auto &row = rows[i];
        if (!row.linear) return blocks[row.first + (y >> 5)].rank(side, y);
        if (row.first == ~0U) return y;
        int k = std::clamp(y - int(row.first), 0, int(row.size));
        return side ? y - k : k;
    }

    FIRIEXP_FEN2_FN void visit(int x, int y, T w) {
        for (int step = top; step; step >>= 1) {
            int i = (unsigned(x) & (-2U * step)) + step;
            if (i > width) continue;
            int side = x >= i;
            if (i < width) {
                int k = project(i, side, y);
                assert(project(i, side, y + 1) == k + 1);
                y = k;
            }
            if (!side) increment(rows[i], y, w);
        }
    }

    template<bool Full>
    FIRIEXP_FEN2_FN T prefix(int x, int d, int u, int step) const {
        T result(0);
        if (!(x & (2U * step - 1))) return result;
        for (; step && d != u; step >>= 1) {
            int i = (unsigned(x) & (-2U * step)) + step;
            if (i == x && i == width) {
                result += range(i, d, u);
                break;
            }
            if (i >= width) continue;
            int l = Full ? 0 : project(i, 0, d), r = project(i, 0, u);
            if (x > i) {
                if constexpr (!Full) d = project(i, 1, d);
                u = project(i, 1, u);
            }
            if (x < i) d = l, u = r;
            else {
                result += range(i, l, r);
                if (x == i) break;
            }
        }
        return result;
    }

    template<bool Full>
    FIRIEXP_FEN2_FN T rectangle(int a, int b, int d, int u) const {
        int step = top;
        if constexpr (Full) return prefix<true>(b, 0, u, step);
        while (!((a ^ b) & step)) {
            int i = (unsigned(a) & (-2U * step)) + step;
            if (i < width) {
                d = project(i, a >= i, d);
                u = project(i, a >= i, u);
                if (d == u) return T(0);
            }
            step >>= 1;
        }
        return prefix<false>(b, d, u, step) - prefix<false>(a, d, u, step);
    }

#if FIRIEXP_HAS_X86_SIMD
    __attribute__((target("popcnt")))
    void visit_fast(int x, int y, T w) { visit(x, y, w); }

    template<bool Full>
    __attribute__((target("popcnt")))
    T query_fast(int a, int b, int d, int u) const { return rectangle<Full>(a, b, d, u); }
#endif

    template<bool Full>
    T query(int a, int b, int d, int u) const {
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT()) return query_fast<Full>(a, b, d, u);
#endif
        return rectangle<Full>(a, b, d, u);
    }

public:
    void build() { build_impl<false>({}); }

    void build(const vector<T>& initial_weights) {
        if (initial_weights.empty()) build();
        else build_impl<true>(initial_weights);
    }

    void prepare_updates() {
        assert(built && path.empty());
        vector<int> head(ys.keys.size());
        path.resize(points.size());
        for (int id = 0; id < (int)points.size(); ++id) {
            int yi = ys.rank(transposed ? points[id].first : points[id].second);
            path[id] = head[yi];
            head[yi] = id + 1;
        }
        struct Cursor { int id = -1, y = -1, k = -1; };
        vector<Cursor> cursor(rows.size());
        updates.reserve(update_capacity);
        for (int yi = 0; yi < int(ys.keys.size()); ++yi) {
            for (int j = head[yi]; j; ) {
                int id = j - 1;
                j = path[id];
                int row = xs.rank(transposed ? points[id].second : points[id].first) + 1;
                int &last = cursor[row].id;
                if (last >= 0 && (transposed ? points[last].first : points[last].second) == ys.keys[yi]) {
                    path[id] = path[last];
                    continue;
                }
                last = id;
                path[id] = updates.size();
                updates.push_back(row);
                for (unsigned i = row; i < rows.size(); i += i & -i) {
                    auto &c = cursor[i];
                    if (c.y != yi) c.y = yi, ++c.k;
                    updates.push_back(c.k);
                }
            }
        }
    }

    void add(int id, T w) {
        assert(0 <= id && id < (int)path.size());
        auto offset = path[id];
        int row = updates[offset++];
        for (unsigned i = row; i < rows.size(); i += i & -i) increment(rows[i], updates[offset++], w);
    }

    void add(Coord x, Coord y, T w) {
        assert(built);
        if (transposed) std::swap(x, y);
        int xi = xs.rank(x);
        assert(xi < width && xs.keys[xi] == x);
        int yi = ys.rank(y);
        assert(yi < int(ys.keys.size()) && ys.keys[yi] == y);
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT()) return visit_fast(xi, yi, w);
#endif
        visit(xi, yi, w);
    }

    T sum(Coord x, Coord y) const {
        assert(built);
        if (transposed) std::swap(x, y);
        return query<true>(0, xs.rank(x), 0, ys.rank(y));
    }

    T sum(Coord l, Coord d, Coord r, Coord u) const {
        assert(built && l <= r && d <= u);
        if (l == r || d == u) return T(0);
        if (transposed) std::swap(l, d), std::swap(r, u);
        int a = xs.rank(l), b = xs.rank(r);
        int di = ys.rank(d), ui = ys.rank(u);
        if (a == b || di == ui) return T(0);
        return query<false>(a, b, di, ui);
    }
};

#undef FIRIEXP_FEN2_FN

/**
 * @brief 2次元Fenwick Tree(2D BIT)
 */

#endif
