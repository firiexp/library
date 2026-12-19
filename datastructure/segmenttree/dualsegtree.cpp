#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DUALSEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DUALSEGTREE_CPP

template <class M>
struct DualSegmentTree{
    using T = typename M::T;
    int n, sz, height{};
    vector<T> lazy;
    explicit DualSegmentTree(int n) : n(n) {
        sz = 1; while(sz < n) sz <<= 1, height++;
        lazy.assign(2*sz, M::e());
    }

    void eval(int k){
        if(lazy[k] == M::e()) return;
        lazy[(k<<1)|0] = M::f(lazy[(k<<1)|0], lazy[k]);
        lazy[(k<<1)|1] = M::f(lazy[(k<<1)|1], lazy[k]);
        lazy[k] = M::e();
    }
    void thrust(int k){ for (int i = height; i; --i) eval(k>>i); }
    int size() const { return n; }

    void set(int k, const T &x) {
        thrust(k += sz);
        lazy[k] = x;
    }

    void apply(int a, int b, const T &x){
        if(a == b) return;
        a += sz; b += sz;
        int ha = __builtin_ctz(a), hb = __builtin_ctz(b);
        for(int i = height; i > ha; --i) eval(a >> i);
        for(int i = height; i > hb; --i) eval((b-1) >> i);
        for (int l = a, r = b; l < r; l >>=1, r >>= 1) {
            if(l&1) lazy[l] = M::f(lazy[l], x), l++;
            if(r&1) --r, lazy[r] = M::f(lazy[r], x);
        }
    }

    T operator[](int k) { return get(k); }
    T get(int k){
        thrust(k += sz);
        return lazy[k];
    }
};
/*
struct Monoid{
    using T = ll;
    static T f(T a, T b) { return a+b; }
    static T e() { return 0; }
};
*/

#endif

/**
 * @brief 双対セグメント木（区間作用と点取得）
 */
