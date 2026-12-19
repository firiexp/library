#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_LAZYSEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_LAZYSEGTREE_CPP

template <class M>
struct LazySegmentTree{
    using T = typename M::T;
    using L = typename M::L;
    int sz, n, height{};
    vector<T> seg; vector<L> lazy;
    explicit LazySegmentTree(int n) : n(n) {
        sz = 1; while(sz < n) sz <<= 1, height++;
        seg.assign(2*sz, M::e());
        lazy.assign(sz, M::l());
    }
    explicit LazySegmentTree(const vector<T> &values) : LazySegmentTree(values.size()) {
        for (int i = 0; i < n; ++i) set_raw(i, values[i]);
        build();
    }

    int size() const { return n; }

    void set_raw(int k, const T &x){ seg[k + sz] = x; }

    void build(){
        for (int i = sz-1; i > 0; --i) seg[i] = M::f(seg[i<<1], seg[(i<<1)|1]);
    }

    void apply_node(int k, const L &x){
        seg[k] = M::g(seg[k], x);
        if(k < sz) lazy[k] = M::h(lazy[k], x);
    }

    void eval(int k){
        if(lazy[k] == M::l()) return;
        apply_node(k<<1, lazy[k]);
        apply_node((k<<1)|1, lazy[k]);
        lazy[k] = M::l();
    }
    void thrust(int k){ for (int i = height; i; --i) eval(k>>i); }
    void recalc(int k) { while(k >>= 1) seg[k] = M::f(seg[(k<<1)|0], seg[(k<<1)|1]);}

    int push_range(int a, int b, int &ha, int hb){
        int split = 31 - __builtin_clz((a ^ (b-1)) | 1);
        if(ha > split && ha > hb) ha = hb > split ? hb : split;
        for(int i = height; i > ha; --i) eval(a >> i);
        for(int i = split; i > hb; --i) eval((b-1) >> i);
        return split;
    }

    void set(int a, const T &x){
        thrust(a += sz);
        seg[a] = x;
        recalc(a);
    }

    void apply(int a, int b, const L &x){
        if(a == b) return;
        a += sz; b += sz;
        int ha = __builtin_ctz(a), hb = __builtin_ctz(b);
        int split = push_range(a, b, ha, hb);
        for (int l = a, r = b; l < r; l >>=1, r >>= 1) {
            if(l&1) apply_node(l++, x);
            if(r&1) apply_node(--r, x);
        }
        for(int i = hb + 1; i <= split; ++i){
            int k = (b-1) >> i;
            seg[k] = M::f(seg[k<<1], seg[(k<<1)|1]);
        }
        recalc(a >> ha);
    }

    T all_query() const { return seg[1]; }

    T get(int k) {
        k += sz;
        thrust(k);
        return seg[k];
    }
    T operator[](int k) { return get(k); }

    T query(int a, int b){ // [l, r)
        if(a == b) return M::e();
        a += sz; b += sz;
        int ha = __builtin_ctz(a), hb = __builtin_ctz(b);
        push_range(a, b, ha, hb);
        T ll = M::e(), rr = M::e();
        for(int l = a, r = b; l < r; l >>=1, r>>=1) {
            if (l & 1) ll = M::f(ll, seg[l++]);
            if (r & 1) rr = M::f(seg[--r], rr);
        }
        return M::f(ll, rr);
    }

    template<class F>
    int search_right(int l, F cond){
        if(l == n) return n;
        thrust(l += sz);
        T val = M::e();
        do {
            while(!(l&1)) l >>= 1;
            T next = M::f(val, seg[l]);
            if(!cond(next)){
                while(l < sz) {
                    eval(l); l <<= 1;
                    next = M::f(val, seg[l]);
                    if (cond(next)){
                        val = move(next);
                        l++;
                    }
                }
                return l - sz;
            }
            val = move(next);
            l++;
        } while((l & -l) != l);
        return n;
    }

    template<class F>
    int search_left(int r, F cond){
        if(r <= 0) return 0;
        thrust((r += sz)-1);
        T val = M::e();
        do {
            r--;
            while(r > 1 && r&1) r >>= 1;
            T next = M::f(seg[r], val);
            if(!cond(next)){
                while(r < sz) {
                    eval(r);
                    r = ((r << 1)|1);
                    next = M::f(seg[r], val);
                    if (cond(next)){
                        val = move(next);
                        r--;
                    }
                }
                return r + 1 - sz;
            }
            val = move(next);
        } while((r & -r) != r);
        return 0;
    }
};

/*
struct Monoid{
    using T = array<mint, 2>;
    using L = array<mint, 2>;
    static T f(T a, T b) { return {a[0]+b[0], a[1]+b[1]}; }
    static T g(T a, L b) {
        return {a[0] * b[0] + a[1] * b[1], a[1]};
    }
    static L h(L a, L b) {
        return {a[0]*b[0], a[1]*b[0]+b[1]};
    }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
};
*/

#endif

/**
 * @brief 遅延セグメント木(Lazy Segment Tree)
 */
