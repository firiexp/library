#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGBEATS_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGBEATS_CPP

template<class T>
class SegmentTreeBeats {
    using Integer = std::conditional_t<std::numeric_limits<T>::is_integer &&
                                       (sizeof(T) <= sizeof(unsigned long long)), T, int>;
    using Unsigned = std::conditional_t<(sizeof(T) > sizeof(unsigned long long)),
                                         __uint128_t, std::make_unsigned_t<decltype(+Integer())>>;
    using Word = std::conditional_t<std::numeric_limits<T>::is_integer, Unsigned, T>;
    static constexpr T upper = std::numeric_limits<T>::max();
    static constexpr T lower = std::numeric_limits<T>::lowest();

    struct State {
        int mnc = 0;
        bool clipped = false;
    };
    struct PackedState {
        unsigned mnc : std::numeric_limits<int>::digits;
        bool clipped : 1;
        PackedState() : mnc(0), clipped(false) {}
    };

    static T value(Word x) {
        if constexpr (std::numeric_limits<T>::is_integer && std::numeric_limits<T>::is_signed) {
            if (x > Word(upper)) return -1 - T(Word(~x));
        }
        return T(x);
    }
    void assign_(int x, T val) {
        auto& now = seg[x];
        if (now.mn == val && now.mx == val) return;
        now.clipped = true;
        now.sum = Word(val) * now.len;
        now.mn = now.mx = val;
        now.mn2 = upper;
        now.mx2 = lower;
        now.mnc = now.mxc = now.len;
        now.add = 0;
    }
    void add_(int x, Word val) {
        if (!val) return;
        auto& now = seg[x];
        if (now.mn != now.mx) {
            now.mn2 = value(now.mn2 + val);
            now.mx2 = value(now.mx2 + val);
            now.add += val;
        } else now.clipped = true;
        now.sum += val * now.len;
        now.mn = value(now.mn + val);
        now.mx = value(now.mx + val);
    }
    void chmin_(int x, T val) {
        if (val >= seg[x].mx) return;
        auto& now = seg[x];
        if (val <= now.mn) return assign_(x, val);
        now.clipped = true;
        now.sum += now.mxc * (Word(val) - now.mx);
        if (now.mn2 == now.mx) now.mn2 = val;
        now.mx = val;
    }
    void chmax_(int x, T val) {
        if (val <= seg[x].mn) return;
        auto& now = seg[x];
        if (val >= now.mx) return assign_(x, val);
        now.clipped = true;
        now.sum += now.mnc * (Word(val) - now.mn);
        if (now.mx2 == now.mn) now.mx2 = val;
        now.mn = val;
    }
    template<bool Chmin = false, bool Chmax = false>
    void pull(int x, T bound = T(0)) {
        auto &now = seg[x];
        const auto &l = seg[x << 1], &r = seg[x << 1 | 1];
        now.sum = l.sum + r.sum;
        if (!Chmin || bound <= now.mn2) {
            now.mn = std::min(l.mn, r.mn);
            if (l.mn < r.mn) now.mnc = l.mnc, now.mn2 = std::min(l.mn2, r.mn);
            else if (r.mn < l.mn) now.mnc = r.mnc, now.mn2 = std::min(r.mn2, l.mn);
            else now.mnc = l.mnc + r.mnc, now.mn2 = std::min(l.mn2, r.mn2);
        }
        if (!Chmax || bound >= now.mx2) {
            now.mx = std::max(l.mx, r.mx);
            if (l.mx > r.mx) now.mxc = l.mxc, now.mx2 = std::max(l.mx2, r.mx);
            else if (r.mx > l.mx) now.mxc = r.mxc, now.mx2 = std::max(r.mx2, l.mx);
            else now.mxc = l.mxc + r.mxc, now.mx2 = std::max(l.mx2, r.mx2);
        }
    }
    void eval(int x) {
        auto &now = seg[x];
        if (!now.clipped) {
            if (!now.add) return;
            add_(x << 1, now.add);
            add_(x << 1 | 1, now.add);
            now.add = 0;
            return;
        }
        now.clipped = false;
        if (now.mn == now.mx) {
            assign_(x << 1, now.mn);
            assign_(x << 1 | 1, now.mn);
            if constexpr (!std::numeric_limits<T>::is_integer) now.add = 0;
            return;
        }
        if constexpr (!std::numeric_limits<T>::is_integer) {
            for (int i = 0; i < 2; ++i) {
                int child = (x << 1) | i;
                add_(child, now.add);
                chmin_(child, now.mx);
                chmax_(child, now.mn);
            }
            now.add = 0;
            return;
        }
        T lo = value(now.mn - now.add), hi = value(now.mx - now.add);
        for (int i = 0; i < 2; ++i) {
            int child = (x << 1) | i;
            chmin_(child, hi);
            chmax_(child, lo);
            add_(child, now.add);
        }
        now.add = 0;
    }
    int endpoint(int i) const {
        int k = base + i;
        return k < 2 * n ? k : 2 * (k - n);
    }
    template<bool Min>
    void clamp_all(int x, T val) {
        const auto &node = seg[x];
        if (Min ? val > node.mx2 || val <= node.mn : val < node.mn2 || val >= node.mx) {
            if constexpr (Min) chmin_(x, val);
            else chmax_(x, val);
            return;
        }
        eval(x);
        clamp_all<Min>(x << 1, val);
        clamp_all<Min>(x << 1 | 1, val);
        pull<Min, !Min>(x, val);
    }
    template<bool Recalc, bool Chmin = false, bool Chmax = false, class F>
    void visit_range(int a, int b, F visit, T bound = T(0)) {
        assert(0 <= a && a <= b && b <= size());
        if (a == b || (Chmin && bound >= seg[1].mx) || (Chmax && bound <= seg[1].mn)) return;
        a = endpoint(a);
        b = endpoint(b);
#if defined(__GNUC__) || defined(__clang__)
        for (int i = a >> 1, j = (b - 1) >> 1; i >= 1024; i >>= 1, j >>= 1) {
            __builtin_prefetch(&seg[i]);
            __builtin_prefetch(&seg[i ^ 1]);
            __builtin_prefetch(&seg[j]);
            __builtin_prefetch(&seg[j ^ 1]);
        }
#endif
        int left = __builtin_ctz(a), right = __builtin_ctz(b);
        for (int i = height - 1, stop = std::min(left, right); i > stop; --i) {
            int x = a >> i, y = b >> i;
            if (i > left) eval(x);
            if (i > right && (i <= left || x != y)) eval(y);
        }
        for (int l = a, r = b; l < r; l >>= 1, r >>= 1) {
            if (l & 1) visit(l++);
            if (r & 1) visit(--r);
        }
        if constexpr (Recalc) {
            for (int i = std::min(left, right) + 1; i < height; ++i) {
                int x = a >> i, y = b >> i;
                if (i > left) pull<Chmin, Chmax>(x, bound);
                if (i > right && (i <= left || x != y)) pull<Chmin, Chmax>(y, bound);
            }
        }
    }
public:
    void chmin(int a, int b, T val) {
        visit_range<true, true, false>(a, b, [&](int x) { clamp_all<true>(x, val); }, val);
    }
    void chmax(int a, int b, T val) {
        visit_range<true, false, true>(a, b, [&](int x) { clamp_all<false>(x, val); }, val);
    }
    void add(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { add_(x, val); });
    }
    int size() const { return seg.empty() ? 0 : seg[1].len; }
    void set(int k, T x) {
        assert(0 <= k && k < size());
        assign(k, k + 1, x);
    }
    void assign(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { assign_(x, val); });
    }
    T get(int i) {
        assert(0 <= i && i < size());
        int k = base + i, depth = height - 1;
        if (k >= 2 * n) {
            k -= n;
            --depth;
        }
        for (int h = depth; h > 0; --h) eval(k >> h);
        return value(seg[k].sum);
    }
    T all_sum() const { return seg.empty() ? T(0) : value(seg[1].sum); }
    T all_min() const { return seg.empty() ? upper : seg[1].mn; }
    T all_max() const { return seg.empty() ? lower : seg[1].mx; }
    T sum(int a, int b) {
        Word res = 0;
        visit_range<false>(a, b, [&](int x) { res += seg[x].sum; });
        return value(res);
    }
    T range_min(int a, int b) {
        T res = upper;
        visit_range<false>(a, b, [&](int x) { res = std::min(res, seg[x].mn); });
        return res;
    }
    T range_max(int a, int b) {
        T res = lower;
        visit_range<false>(a, b, [&](int x) { res = std::max(res, seg[x].mx); });
        return res;
    }
    struct alignas(sizeof(T) == 8 ? 64 : alignof(Word)) M
        : std::conditional_t<(sizeof(T) <= sizeof(int)), PackedState, State> {
        Word sum = 0, add = 0;
        T mx = lower, mx2 = lower, mn = upper, mn2 = upper;
        int mxc = 0, len = 0;
    };
    std::vector<M> seg;
    int n = 0, height = 0, base = 0;
    SegmentTreeBeats() = default;
    SegmentTreeBeats(const std::vector<T>& v) {
        assert(v.size() <= std::numeric_limits<int>::max() / 4 + 1);
        n = std::max(1, int(v.size()));
        base = 1;
        height = 1;
        while (base < n) base <<= 1, ++height;
        seg.resize(2 * n);
        for (int i = 0; i < int(v.size()); ++i) {
            int k = base + i;
            if (k >= 2 * n) k -= n;
            auto &node = seg[k];
            node.sum = node.mx = node.mn = v[i];
            node.len = node.mxc = node.mnc = 1;
        }
        for (int i = n - 1; i >= 1; --i) {
            seg[i].len = seg[i << 1].len + seg[i << 1 | 1].len;
            pull(i);
        }
    }
};

#endif

/**
 * @brief Segment Tree Beats!
 */
