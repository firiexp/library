#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_DETAIL_OFFLINE_RECTANGLE_SWEEP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_DETAIL_OFFLINE_RECTANGLE_SWEEP_CPP

namespace offline_rectangle_detail {

inline void check([[maybe_unused]] bool valid) {
#if defined(assert)
    assert(valid);
#elif defined(LOCAL)
    if (!valid) std::abort();
#endif
}

template<class C>
struct Key { C value; int index; };

template<class C>
inline void order(vector<Key<C>> &a) {
    if constexpr (is_integral_v<C> && sizeof(C) <= sizeof(unsigned long long)) {
        if (a.size() >= 1024) {
            using U = unsigned long long;
            C lo = a.front().value, hi = lo;
            for (const auto &e : a) {
                if (e.value < lo) lo = e.value;
                if (hi < e.value) hi = e.value;
            }
            constexpr int bits = 11, mask = (1 << bits) - 1;
            vector<int> count(mask + 1);
            vector<Key<C>> buf(a.size());
            U width = U(hi) - U(lo);
            for (int s = 0; width; s += bits, width >>= bits) {
                auto digit = [&](C x) { return ((U(x) - U(lo)) >> s) & mask; };
                int n = width > mask ? mask + 1 : int(width) + 1;
                fill_n(count.begin(), n, 0);
                for (const auto &e : a) ++count[digit(e.value)];
                int sum = 0;
                for (int i = 0; i < n; ++i) {
                    sum += count[i];
                    count[i] = sum - count[i];
                }
                for (const auto &e : a) buf[count[digit(e.value)]++] = e;
                a.swap(buf);
            }
            return;
        }
    }
    sort(a.begin(), a.end(), [](const auto &x, const auto &y) {
        return x.value < y.value;
    });
}

template<bool RectangleAdd, class T, class Coord, class Operation>
inline vector<T> solve(const vector<Operation> &ops) {
    check(ops.size() <= ~0U / 4);
    int n = ops.size();
    while (n && !ops[n - 1].type) --n;
    if (!n) return {};
    int first = 0;
    while (!ops[first].type) ++first;
    int q = 0;
    for (int i = first; i < n; ++i) q += ops[i].type;
    if (q == n) return vector<T>(q, T(0));

    auto is_point = [&](int i) { return bool(ops[i].type) == RectangleAdd; };
    int points = RectangleAdd ? q : n - q;
    int rectangles = n - points;
    constexpr int block = 128;
    struct Event {
        int time, low, high;
        int begin() const { return low < 0 ? ~low : low; }
        bool update() const { return (high != 0) == RectangleAdd; }
    };
    vector<Event> events;
    bool small = min(q, n - q) <= 32 || n <= block;
    int height = 0;
    if (!small) {
        struct Range { int l, r; };
        auto ranks = [&](auto edges, Coord Operation::*lo, Coord Operation::*hi, vector<Range> &rank) {
            constexpr bool by_edges = decltype(edges)::value;
            vector<Key<Coord>> keys;
            keys.reserve(by_edges ? 2 * rectangles : points);
            for (int i = 0; i < n; ++i) if (is_point(i) != by_edges) {
                keys.push_back({ops[i].*lo, i});
                if constexpr (by_edges) keys.push_back({ops[i].*hi, i + n});
            }
            order(keys);
            vector<Coord> values;
            values.reserve(keys.size());
            for (const auto &e : keys) {
                if (values.empty() || values.back() < e.value) values.push_back(e.value);
                (e.index < n ? rank[e.index].l : rank[e.index - n].r) = int(values.size()) - 1 + by_edges;
            }
            vector<Key<Coord>>().swap(keys);
            int m = values.size();
            auto assign = [&](auto locate) {
                for (int i = 0; i < n; ++i) if (is_point(i) == by_edges) {
                    rank[i].l = locate(ops[i].*lo);
                    if constexpr (!by_edges) rank[i].r = locate(ops[i].*hi);
                }
            };
            auto bound = [&](const Coord &x, int l, int r) {
                for (int len = r - l; len > 0; len >>= 1) {
                    int k = l + len - (len >> 1);
                    if (by_edges ? !(x < values[k - 1]) : values[k - 1] < x) l = k;
                }
                return l;
            };
            if constexpr (is_integral_v<Coord> && sizeof(Coord) <= sizeof(unsigned long long)) {
                using U = unsigned long long;
                U low = U(values.front()), width = U(values.back()) - low;
                int shift = 0;
                while ((width >> shift) > 2 * values.size()) ++shift;
                vector<int> starts((width >> shift) + 2);
                for (Coord v : values) ++starts[((U(v) - low) >> shift) + 1];
                for (size_t i = 1; i < starts.size(); ++i) starts[i] += starts[i - 1];
                assign([&](Coord x) {
                    if (U(x) - low > width) return x < values.front() ? 0 : m;
                    size_t k = (U(x) - low) >> shift;
                    if (!shift) return starts[k + by_edges];
                    return bound(x, starts[k], starts[k + 1]);
                });
            } else assign([&](const Coord &x) { return bound(x, 0, m); });
            return m + by_edges;
        };
        vector<Range> y(n), x;
        auto compress = [&](auto by_edges) {
            height = ranks(by_edges, &Operation::y, &Operation::u, y);
            x.resize(n);
            return ranks(by_edges, &Operation::x, &Operation::z, x);
        };
        int width = points > 2 * rectangles ? compress(true_type{}) : compress(false_type{});
        auto visit = [&](auto put) {
            for (int i = 0; i < n; ++i) if (is_point(i)) put(x[i].l, Event{i, y[i].l, 0});
            for (int i = 0; i < n; ++i) if (!is_point(i)) {
                auto [l, r] = y[i];
                if (x[i].l == x[i].r || l == r) continue;
                if (RectangleAdd || x[i].l) put(x[i].l, Event{i, RectangleAdd ? l : ~l, r});
                if (!RectangleAdd || x[i].r < width) put(x[i].r, Event{i, RectangleAdd ? ~l : l, r});
            }
        };
        vector<int> end(width + 1);
        visit([&](int col, const Event &) { ++end[col]; });
        for (int i = 1; i <= width; ++i) end[i] += end[i - 1];
        if (end[width] == points) return vector<T>(q, T(0));
        events.resize(end[width]);
        visit([&](int col, const Event &e) { events[--end[col]] = e; });
    }

    vector<T> data;
    data.reserve(n);
    for (int i = 0; i < n; ++i) data.push_back(ops[i].type ? T(0) : ops[i].w);
    auto direct = [&](int l, int r, bool forward) {
        int list[block], count = 0;
        for (int k = l; k < r; ++k) {
            int i = forward ? k : r - 1 - (k - l);
            if (ops[i].type != forward) {
                check(count < block);
                list[count++] = i;
                continue;
            }
            for (int h = 0; h < count; ++h) {
                int j = list[h];
                const auto &p = ops[forward == RectangleAdd ? i : j];
                const auto &a = ops[forward == RectangleAdd ? j : i];
                int inside = int(!(p.x < a.x)) & int(p.x < a.z) & int(!(p.y < a.y)) & int(p.y < a.u);
                data[forward ? i : j] += inside ? data[forward ? j : i] : T(0);
            }
        }
    };
    auto finish = [&] {
        vector<T> ans;
        ans.reserve(q);
        for (int i = first; i < n; ++i) if (ops[i].type) ans.push_back(data[i]);
        return ans;
    };
    if (small) {
        direct(0, n, q >= n - q);
        return finish();
    }

    vector<T> bit(height + 1, T(0));
    auto modify = [&](const Event &e) {
        const T &w = data[e.time];
        if constexpr (RectangleAdd) {
            int l = e.begin(), r = e.high;
            T a = e.low < 0 ? -w : w;
            for (; l < r; l |= l + 1) bit[l + 1] += a;
            if (l > height) l = height;
            for (; r < l; r |= r + 1) bit[r + 1] += -a;
        } else {
            for (int i = e.low; i < height; i |= i + 1) bit[i + 1] += w;
        }
    };
    auto query = [&](const Event &e) {
        T &v = data[e.time];
        if constexpr (RectangleAdd) {
            for (int i = e.low + 1; i; i &= i - 1) v += bit[i];
        } else {
            int l = e.begin(), r = e.high;
            T lo(0), hi(0);
            while (l != r) {
                lo += bit[l];
                hi += bit[r];
                l &= l - 1;
                r &= r - 1;
            }
            if (e.low < 0) v = v - (hi - lo);
            else v += hi - lo;
        }
    };
    if (first) {
        int k = 0;
        for (auto e : events) {
            if (e.time < first) modify(e);
            else {
                if (!e.update()) query(e);
                events[k++] = e;
            }
        }
        if (first + q == n) return finish();
        events.resize(k);
        fill(bit.begin(), bit.end(), T(0));
    }

    vector<Event> scratch(events.size());
    auto divide = [&](auto &&self, Event *a, Event *b, int len, int l, int r, int step) -> void {
        if (!len) return;
        if (r - l <= block) return direct(l, r, true);
        int mid = (l + r) / 2, split = 0, right = len;
        for (int i = step > 0 ? 0 : len - 1; unsigned(i) < unsigned(len); i += step) {
            const auto &e = a[i];
            if (e.time < mid) {
                b[split++] = e;
                if (e.update()) modify(e);
            } else {
                b[--right] = e;
                if (!e.update()) query(e);
            }
        }
        check(split == right);
        if (len >= height / 8) fill(bit.begin(), bit.end(), T(0));
        else {
            auto clear = [&](int i) {
                for (; i < height; i |= i + 1) bit[i + 1] = T(0);
            };
            for (int i = 0; i < split; ++i) if (b[i].update()) {
                clear(b[i].begin());
                if constexpr (RectangleAdd) clear(b[i].high);
            }
        }
        self(self, b, a, split, l, mid, 1);
        self(self, b + split, a + split, len - split, mid, r, -1);
    };
    divide(divide, events.data(), scratch.data(), events.size(), first, n, 1);
    return finish();
}

}

#endif

/**
 * @brief オフライン長方形クエリの共通処理
 */
