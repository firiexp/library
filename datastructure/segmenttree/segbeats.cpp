#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGBEATS_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGBEATS_CPP

template<class T>
class SegmentTreeBeats {
    using Integer = std::conditional_t<std::is_integral_v<T>, T, int>;
    using Word = std::conditional_t<std::is_integral_v<T>, std::make_unsigned_t<decltype(+Integer())>, T>;
    static constexpr T upper = std::numeric_limits<T>::max();
    static constexpr T lower = std::numeric_limits<T>::lowest();

    static T value(Word x) {
        if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
            if (x > Word(upper)) return -1 - T(Word(~x));
        }
        return T(x);
    }
    void assign_(int x, T val) {
        auto& now = seg[x];
        if (!now.len || (now.mn == val && now.mx == val)) return;
        now.sum = Word(val) * now.len;
        now.mn = now.mx = val;
        now.mn2 = upper;
        now.mx2 = lower;
        now.mnc = now.mxc = now.len;
        now.add = 0;
    }
    void add_(int x, Word val){
        if(!val || !seg[x].len) return;
        auto& now = seg[x];
        if (now.mn != now.mx) {
            now.mn2 = value(now.mn2 + val);
            now.mx2 = value(now.mx2 + val);
            now.add += val;
        }
        now.sum += val * now.len;
        now.mn = value(now.mn + val);
        now.mx = value(now.mx + val);
    }
    void chmin_(int x, T val){
        if(val >= seg[x].mx) return;
        auto& now = seg[x];
        if (val <= now.mn) return assign_(x, val);
        now.sum += now.mxc * (Word(val) - now.mx);
        if(now.mn2 == now.mx) now.mn2 = val;
        now.mx = val;
    }
    void chmax_(int x, T val){
        if(val <= seg[x].mn) return;
        auto& now = seg[x];
        if (val >= now.mx) return assign_(x, val);
        now.sum += now.mnc * (Word(val) - now.mn);
        if(now.mx2 == now.mn) now.mx2 = val;
        now.mn = val;
    }
    void pull(int x){
        M& now = seg[x], &l = seg[(x<<1)|0], &r = seg[(x<<1)|1];
        now.sum = l.sum + r.sum;
        now.mn = std::min(l.mn, r.mn);
        now.mx = std::max(l.mx, r.mx);
        if(l.mn < r.mn) now.mnc = l.mnc, now.mn2 = std::min(l.mn2, r.mn);
        else if(r.mn < l.mn) now.mnc = r.mnc, now.mn2 = std::min(r.mn2, l.mn);
        else now.mnc = l.mnc + r.mnc, now.mn2 = std::min(l.mn2, r.mn2);
        if(l.mx > r.mx) now.mxc = l.mxc, now.mx2 = std::max(l.mx2, r.mx);
        else if(r.mx > l.mx) now.mxc = r.mxc, now.mx2 = std::max(r.mx2, l.mx);
        else now.mxc = l.mxc + r.mxc, now.mx2 = std::max(l.mx2, r.mx2);
    }
    void eval(int x){
        auto &now = seg[x];
        if (now.mn == now.mx) {
            assign_(x << 1, now.mn);
            assign_(x << 1 | 1, now.mn);
            return;
        }
        if constexpr (!std::is_integral_v<T>) {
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
    void thrust(int k){ for (int i = height-1, stop = __builtin_ctz(k); i > stop; --i) eval(k>>i); }
    void recalc(int k) { k = k >> __builtin_ctz(k); while(k >>= 1) pull(k);}

    void in_chmin(int x, T val) {
        if(seg[x].mx2 < val || val <= seg[x].mn) chmin_(x, val);
        else {
            eval(x);
            in_chmin((x<<1)|0, val);
            in_chmin((x<<1)|1, val);
            pull(x);
        }
    }
    void in_chmax(int x, T val) {
        if(seg[x].mn2 > val || val >= seg[x].mx) chmax_(x, val);
        else {
            eval(x);
            in_chmax((x<<1)|0, val);
            in_chmax((x<<1)|1, val);
            pull(x);
        }
    }
    template<bool Recalc, class F>
    void visit_range(int a, int b, F visit) {
        if (a == b) return;
        thrust(a += n);
        thrust(b += n);
        for(int l = a, r = b; l < r; l >>=1, r>>=1) {
            if (l & 1) visit(l++);
            if (r & 1) visit(--r);
        }
        if constexpr (Recalc) {
            recalc(a);
            recalc(b);
        }
    }
public:
    void chmin(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { in_chmin(x, val); });
    }
    void chmax(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { in_chmax(x, val); });
    }
    void add(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { add_(x, val); });
    }
    int size() const { return seg.empty() ? 0 : seg[1].len; }
    void set(int k, T x) { assign(k, k + 1, x); }
    void assign(int a, int b, T val) {
        visit_range<true>(a, b, [&](int x) { assign_(x, val); });
    }
    T get(int i) {
        int k = i + n;
        for (int h = height - 1; h > 0; --h) eval(k >> h);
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
    struct M {
        Word sum = 0, add = 0;
        T mx = lower, mx2 = lower, mn = upper, mn2 = upper;
        int mxc = 0, mnc = 0, len = 0;
    };
    std::vector<M> seg;
    int n = 0, height = 0;
    SegmentTreeBeats() = default;
    SegmentTreeBeats(const std::vector<T>& v){
        n = 1, height = 1;
        while(n < static_cast<int>(v.size())) n <<= 1, height++;
        seg.resize(2*n);
        for (int i = 0; i < static_cast<int>(v.size()); ++i) {
            seg[i+n].sum = seg[i+n].mx = seg[i+n].mn = v[i];
            seg[i+n].len = 1;
            seg[i+n].mxc = seg[i+n].mnc = 1;
        }
        for (int i = n-1; i >= 1; --i) {
            seg[i].len = seg[i << 1].len + seg[i << 1 | 1].len;
            pull(i);
        }
    }
};

#endif

/**
 * @brief Segment Tree Beats!
 */
