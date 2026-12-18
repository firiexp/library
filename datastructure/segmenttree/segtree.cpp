#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGTREE_CPP

template <class M>
struct SegmentTree{
    using T = typename M::T;
    int sz = 1, n;
    vector<T> seg;
    explicit SegmentTree(int n) : n(n) {
        while (sz < n) sz <<= 1;
        seg.assign(2*sz, M::e());
    }
    explicit SegmentTree(const vector<T> &values) : n(values.size()) {
        while (sz < n) sz <<= 1;
        const T identity = M::e();
        seg.reserve(2 * sz);
        seg.resize(sz, identity);
        seg.insert(seg.end(), values.begin(), values.end());
        seg.resize(2 * sz, identity);
        build();
    }

    int size() const { return n; }

    void set_raw(int k, const T &x){ seg[k + sz] = x; }

    void build(){
        for (int i = sz-1; i > 0; --i) seg[i] = M::f(seg[2*i], seg[2*i+1]);
    }

    void set(int k, const T &x){
        k += sz;
        seg[k] = x;
        while (k >>= 1) seg[k] = M::f(seg[2*k], seg[2*k+1]);
    }

    T all_query() const { return seg[1]; }

    T query(int a, int b) const {
        T l = M::e(), r = M::e();
        for(a += sz, b += sz; a < b; a >>=1, b>>=1){
            if(a & 1) l = M::f(l, seg[a++]);
            if(b & 1) r = M::f(seg[--b], r);
        }
        return M::f(l, r);
    }

    template<class F>
    int search_right(int l, F cond) const {
        if(l == n) return n;
        T val = M::e();
        l += sz;
        do {
            while(!(l&1)) l >>= 1;
            T next = M::f(val, seg[l]);
            if(!cond(next)){
                while(l < sz) {
                    l <<= 1;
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
    int search_left(int r, F cond) const {
        if(r == 0) return 0;
        T val = M::e();
        r += sz;
        do {
            r--;
            while(r > 1 && (r & 1)) r >>= 1;
            T next = M::f(seg[r], val);
            if(!cond(next)){
                while(r < sz) {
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
    T get(int k) const { return seg[k + sz]; }
    T operator[](int k) const { return get(k); }
};


/*
struct Monoid{
    using T = array<mint, 2>;
    static T f(T a, T b) { return {a[0]*b[0], a[1]*b[0]+b[1]}; }
    static T e() { return {1, 0}; }
};
*/

#endif

/**
 * @brief セグメント木
 */
