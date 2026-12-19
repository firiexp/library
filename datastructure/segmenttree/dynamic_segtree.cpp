#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_SEGTREE_CPP

template <class M>
struct DynamicSegmentTree{
    using T = typename M::T;
    struct Node{
        T val;
        int l, r;
    };

    long long n{};
    vector<Node> node;
    int root;

    explicit DynamicSegmentTree(long long n): n(n), root(-1) {}

    long long size() const { return n; }

    void reserve(size_t sz){
        node.reserve(sz);
    }

    void set(long long k, const T &x){
        if(n == 0) return;
        update_(root, k, x, 0, n);
    }

    void add(long long k, const T &x){
        if(n == 0) return;
        add_(root, k, x, 0, n);
    }

    T query(long long a, long long b) const {
        if(n == 0 || b <= a) return M::e();
        return query_(root, a, b, 0, n);
    }

    T all_query() const { return value(root); }

    T get(long long k) const {
        if(n == 0) return M::e();
        int id = root;
        long long l = 0, r = n;
        while(id != -1 && r-l > 1){
            long long m = l + ((r-l)>>1);
            if(k < m){
                id = node[id].l;
                r = m;
            }else{
                id = node[id].r;
                l = m;
            }
        }
        return value(id);
    }
    T operator[](const long long &k) const { return get(k); }

    template<class F>
    long long search_right(long long l, F cond) const {
        T acc = M::e();
        return search_right_(root, l, 0, n, acc, cond);
    }

    template<class F>
    long long search_left(long long r, F cond) const {
        T acc = M::e();
        return search_left_(root, r, 0, n, acc, cond);
    }

private:
    template<class F>
    long long search_right_(int id, long long a, long long l, long long r, T &acc, F &cond) const {
        if(id == -1 || r <= a) return n;
        if(a <= l){
            T next = M::f(acc, node[id].val);
            if(cond(next)){
                acc = move(next);
                return n;
            }
            if(r-l == 1) return l;
        }
        long long m = l + ((r-l)>>1);
        long long result = search_right_(node[id].l, a, l, m, acc, cond);
        if(result != n) return result;
        return search_right_(node[id].r, a, m, r, acc, cond);
    }

    template<class F>
    long long search_left_(int id, long long a, long long l, long long r, T &acc, F &cond) const {
        if(id == -1 || a <= l) return 0;
        if(r <= a){
            T next = M::f(node[id].val, acc);
            if(cond(next)){
                acc = move(next);
                return 0;
            }
            if(r-l == 1) return r;
        }
        long long m = l + ((r-l)>>1);
        long long result = search_left_(node[id].r, a, m, r, acc, cond);
        if(result != 0) return result;
        return search_left_(node[id].l, a, l, m, acc, cond);
    }

    int make_node(const T &v, int l, int r){
        node.push_back({v, l, r});
        return (int)node.size()-1;
    }

    void update_(int &id, long long k, const T &x, long long l, long long r){
        if(id == -1) id = make_node(M::e(), -1, -1);
        if(l+1 == r){
            node[id].val = x;
            return;
        }
        long long m = l + ((r-l)>>1);
        if(k < m){
            int child = node[id].l;
            update_(child, k, x, l, m);
            node[id].l = child;
        }else{
            int child = node[id].r;
            update_(child, k, x, m, r);
            node[id].r = child;
        }
        node[id].val = M::f(value(node[id].l), value(node[id].r));
    }

    void add_(int &id, long long k, const T &x, long long l, long long r){
        if(id == -1) id = make_node(M::e(), -1, -1);
        if(l+1 == r){
            node[id].val = M::f(node[id].val, x);
            return;
        }
        long long m = l + ((r-l)>>1);
        if(k < m){
            int child = node[id].l;
            add_(child, k, x, l, m);
            node[id].l = child;
        }else{
            int child = node[id].r;
            add_(child, k, x, m, r);
            node[id].r = child;
        }
        node[id].val = M::f(value(node[id].l), value(node[id].r));
    }

    T query_(int id, long long a, long long b, long long l, long long r) const {
        if(id == -1 || r <= a || b <= l) return M::e();
        if(a <= l && r <= b) return node[id].val;
        long long m = l + ((r-l)>>1);
        return M::f(query_(node[id].l, a, b, l, m), query_(node[id].r, a, b, m, r));
    }

    T value(int id) const {
        return id == -1 ? M::e() : node[id].val;
    }
};

/*
struct Monoid{
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};
*/

#endif

/**
 * @brief 動的セグメント木
 */
