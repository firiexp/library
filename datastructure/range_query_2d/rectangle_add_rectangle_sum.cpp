#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_RECTANGLE_SUM_CPP

#include "../../util/internal/packed_radix.cpp"

template<class T, class Coord = int>
class RectangleAddRectangleSum {
    static constexpr bool small = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8;
#ifdef __SIZEOF_INT128__
    static constexpr bool wide = is_same_v<T, __int128>;
    using Other = conditional_t<wide, unsigned __int128, T>;
#else
    static constexpr bool wide = false;
    using Other = T;
#endif
    using Value = conditional_t<is_same_v<T, float>, double, Other>;
    using S = conditional_t<small, unsigned long long, Value>;

    static S span(Coord r, Coord l) {
        if constexpr (is_floating_point_v<T>) {
            if constexpr (is_integral_v<Coord> && !is_same_v<Coord, bool> && sizeof(Coord) <= 8) {
                using U = unsigned long long;
                return S(U(r) - U(l));
            }
#ifdef __SIZEOF_INT128__
            if constexpr (is_same_v<Coord, __int128> || is_same_v<Coord, unsigned __int128>) {
                using U = unsigned __int128;
                return S(U(r) - U(l));
            }
#endif
        }
        return S(r) - S(l);
    }

    static S position(Coord value, Coord origin) {
        if constexpr (is_floating_point_v<T>) return span(value, origin);
        else return S(value);
    }

    struct Rectangle {
        Coord l, d, r, u;
        T w;
        int query;
    };
    vector<Rectangle> ops;
    int query_count = 0;

    struct Coefficients {
        S w, xw, yw, xyw;

        void add(const Coefficients &b) {
            w += b.w;
            xw += b.xw;
            yw += b.yw;
            xyw += b.xyw;
        }

        S eval(S x, S y) const {
            return x * (y * w - yw) - y * xw + xyw;
        }
    };

    void solve_impl(vector<S> &ans) const {
        int n = int(ops.size());
        while (n && ops[n - 1].query < 0) --n;
        if (!n) return;
        vector<int> queries(n + 1);
        for (int i = 0; i < n; ++i) queries[i + 1] = queries[i] + (ops[i].query >= 0);

        auto apply = [&](const Rectangle &a, const Rectangle &b) {
            Coord l = max(a.l, b.l), r = min(a.r, b.r);
            if (l >= r) return;
            Coord d = max(a.d, b.d), u = min(a.u, b.u);
            if (d < u) ans[b.query] += span(r, l) * span(u, d) * S(a.w);
        };
        auto direct = [&](int l, int r, int *active) {
            int size = 0;
            for (int i = l; i < r; ++i) {
                if (ops[i].query < 0) active[size++] = i;
                else for (int j = 0; j < size; ++j) apply(ops[active[j]], ops[i]);
            }
        };
        auto small_range = [](int length, int q, bool grouped = false) {
            return length <= (grouped && sizeof(S) <= 8 ? 64 : 128) || min(q, length - q) <= 12;
        };
        int first = n - queries[n];
        if (small_range(n, queries[n], !queries[first])) {
            vector<int> active(first);
            return direct(0, n, active.data());
        }

        vector<int> xs(2 * n), ys(2 * n), rank(2 * n);
        int height = 0;
        {
            auto x = [&](int i) { return i & 1 ? ops[i / 2].r : ops[i / 2].l; };
            auto y = [&](int i) { return i & 1 ? ops[i / 2].u : ops[i / 2].d; };
            vector<uint64_t> key, buf;
            auto sorted = [&](auto coord, vector<int> &order) {
                if constexpr (is_integral_v<Coord> && !is_same_v<Coord, bool> && sizeof(Coord) <= 8) {
                    Coord lo = coord(0), hi = coord(1);
                    uint64_t limit = max(2048, 2 * n);
                    for (int i = 2; i < 2 * n; i += 2) {
                        lo = min(lo, coord(i));
                        hi = max(hi, coord(i + 1));
                        if (uint64_t(hi) - uint64_t(lo) >= limit) break;
                    }
                    uint64_t width = uint64_t(hi) - uint64_t(lo);
                    if (width < limit) {
                        vector<int> count(width + 1);
                        for (int i = 0; i < 2 * n; ++i) ++count[uint64_t(coord(i)) - uint64_t(lo)];
                        partial_sum(count.begin(), count.end(), count.begin());
                        for (int i = 2 * n; i--;) order[--count[uint64_t(coord(i)) - uint64_t(lo)]] = i;
                        return;
                    }
                    constexpr uint64_t low = uint64_t(numeric_limits<Coord>::lowest());
                    key.resize(2 * n);
                    for (int i = 0; i < 2 * n; ++i)
                        key[i] = ((uint64_t(coord(i)) - low) << 32) | unsigned(i);
                    packed_radix_detail::sort_by_high_word(key, buf);
                    if constexpr (sizeof(Coord) > 4) {
                        for (uint64_t &v : key) {
                            int i = int(uint32_t(v));
                            uint64_t d = uint64_t(coord(i)) - low;
                            v = ((d >> 32) << 32) | unsigned(i);
                        }
                        packed_radix_detail::sort_by_high_word(key, buf);
                    }
                    for (int i = 0; i < 2 * n; ++i) order[i] = int(uint32_t(key[i]));
                    return;
                }
                iota(order.begin(), order.end(), 0);
                sort(order.begin(), order.end(), [&](int i, int j) { return coord(i) < coord(j); });
            };
            sorted(y, ys);
            sorted(x, xs);
            for (int i = 0; i < 2 * n; ++i) {
                if (!i || y(ys[i - 1]) < y(ys[i])) ++height;
                if (height > 128) {
                    height = 0;
                    break;
                }
                rank[ys[i]] = height;
            }
        }

        const Coord &left = ops[xs[0] / 2].l, &bottom = ops[ys[0] / 2].d;
        if (!height) {
            for (int i = 0; i < 2 * n; ++i) rank[i] = ops[i / 2].query < 0 ? i + 1 : -1 - i;
            for (int &i : xs) i = rank[i];
            for (int &i : ys) i = rank[i];
        } else {
            for (int &i : xs) i = ops[i / 2].query < 0 ? i + 1 : -1 - i;
        }
        Coefficients zero{S(0), S(0), S(0), S(0)};
        vector<Coefficients> bit((height ? height : 2 * (n - queries[n])) + 1, zero);
        auto scan = [&](const int *xx, const int *yy, int l, int mid, int r) {
            auto update = [&](int code) { return unsigned(code) - 1 < unsigned(2 * mid); };
            int h = height;
            if (!h) {
                for (int i = l * 2; i < r * 2; ++i) {
                    h += update(yy[i]);
                    rank[abs(yy[i]) - 1] = h;
                }
            }
            fill_n(bit.begin(), h + 1, zero);
            auto add = [&](unsigned y, const Coefficients &v) {
                for (; y <= unsigned(h); y += y & -y) bit[y].add(v);
            };
            auto prefix = [&](int y) {
                Coefficients res = zero;
                for (; y; y &= y - 1) res.add(bit[y]);
                return res;
            };
            for (int i = l * 2; i < r * 2; ++i) {
                int code = xx[i], id = abs(code) - 1;
                const auto &op = ops[id / 2];
                if (update(code)) {
                    S w = S(op.w), x = position(id & 1 ? op.r : op.l, left);
                    if (id & 1) w = S(0) - w;
                    S xw = x * w;
                    S d = position(op.d, bottom);
                    add(rank[id & ~1], {w, xw, d * w, d * xw});
                    S neg_u = S(0) - position(op.u, bottom);
                    add(rank[id | 1], {S(0) - w, S(0) - xw, neg_u * w, neg_u * xw});
                } else if (code < -2 * mid) {
                    S x = position(id & 1 ? op.r : op.l, left);
                    S v = prefix(rank[id | 1]).eval(x, position(op.u, bottom))
                        - prefix(rank[id & ~1]).eval(x, position(op.d, bottom));
                    if (id & 1) ans[op.query] += v;
                    else ans[op.query] = ans[op.query] - v;
                }
            }
        };

        if (!queries[first]) return scan(xs.data(), ys.data(), 0, first, n);
        vector<int> xt(2 * n), yt(height ? 0 : 2 * n);
        auto divide = [&](auto &&self, int *x, int *y, int *tx, int *ty, int l, int r) -> void {
            int q = queries[r] - queries[l];
            if (queries[l + q] == queries[r]) return;
            if (small_range(r - l, q)) return direct(l, r, tx + 2 * l);
            if (queries[r - q] == queries[l]) return scan(x, y, l, r - q, r);
            int mid = l + (r - l) / 2;
            if (mid - l > queries[mid] - queries[l] && queries[r] > queries[mid]) scan(x, y, l, mid, r);
            auto split = [&](const int *src, int *dst) {
                int a = 2 * l, b = 2 * mid;
                for (int i = a; i < 2 * r; ++i) {
                    bool left = abs(src[i]) <= 2 * mid;
                    dst[left ? a : b] = src[i];
                    a += left;
                    b += !left;
                }
            };
            split(x, tx);
            if (!height) split(y, ty);
            self(self, tx, ty, x, y, l, mid);
            self(self, tx, ty, x, y, mid, r);
        };
        divide(divide, xs.data(), ys.data(), xt.data(), yt.data(), 0, n);
    }

public:
    void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w) {
        assert(l <= r && d <= u);
        if constexpr (is_floating_point_v<T>) assert(isfinite(w));
        if (l != r && d != u) ops.push_back({l, d, r, u, w, -1});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        assert(l <= r && d <= u);
        assert(query_count < numeric_limits<int>::max());
        if (!ops.empty() && l != r && d != u) ops.push_back({l, d, r, u, T(0), query_count});
        ++query_count;
    }

    vector<T> solve() const {
        assert(ops.size() <= numeric_limits<int>::max() / 2);
        if (!query_count) return {};
        if (ops.empty()) return vector<T>(query_count, T(0));
        vector<S> ans(query_count, S(0));
        solve_impl(ans);
        if constexpr (is_same_v<T, S>) {
            if constexpr (is_floating_point_v<T>)
                assert(all_of(ans.begin(), ans.end(), [](S x) { return isfinite(x); }));
            return ans;
        } else {
            vector<T> res;
            res.reserve(query_count);
            for (S x : ans) {
                if constexpr ((small && is_signed_v<T>) || wide) {
                    if (x > S(numeric_limits<T>::max())) {
                        assert(x >= S(numeric_limits<T>::min()));
                        res.push_back(T(-1 - T(~x)));
                        continue;
                    }
                }
                if constexpr (is_floating_point_v<T>) assert(abs(x) <= numeric_limits<T>::max());
                res.push_back(T(x));
            }
            return res;
        }
    }
};

#endif

/**
 * @brief 操作順に処理する長方形加算・長方形和
 */
