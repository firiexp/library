#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_SEGTREE_CPP

template <class M>
struct PersistentSegmentTree{
    using T = typename M::T;
    class Cursor {
        friend struct PersistentSegmentTree;
        const PersistentSegmentTree *owner_;
        int id_, l_, r_;

        Cursor(const PersistentSegmentTree *owner, int id, int l, int r)
            : owner_(owner), id_(id), l_(l), r_(r) {}

    public:
        T all_query() const { return owner_->node[id_].val; }
        pair<int, int> range() const { return {l_, r_}; }
        bool empty() const { return l_ == r_; }
        bool is_leaf() const { return r_ - l_ == 1; }
        int index() const {
            assert(is_leaf());
            return l_;
        }
    };

    struct Children {
        Cursor low;
        Cursor high;
    };

    struct Node{
        T val;
        int l, r;
    };

    int n{}, empty_id = -1;
    vector<Node> node;
    vector<int> root;

    explicit PersistentSegmentTree(int n): n(n), empty_id(0){
        node.push_back({M::e(), 0, 0});
        root.push_back(0);
    }
    explicit PersistentSegmentTree(const vector<T> &v, size_t node_count = 0): n(v.size()){
        node.reserve(max(node_count, n ? 2 * (size_t)n - 1 : 1));
        if(n == 0){
            node.push_back({M::e(), -1, -1});
            root.push_back(0);
        }else{
            root.push_back(build(0, n, v));
        }
    }

    int size() const { return n; }

    void reserve(size_t node_count) { node.reserve(node_count); }

    int latest_version() const { return root.size()-1; }
    int versions() const { return root.size(); }

    Cursor root_cursor(int t) const {
        assert(0 <= t && t < versions());
        return Cursor(this, root[t], 0, n);
    }
    Cursor root_cursor() const { return root_cursor(latest_version()); }

    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this && !cur.empty() && !cur.is_leaf());
        int m = cur.l_ + ((cur.r_ - cur.l_) >> 1);
        return {
            Cursor(this, node[cur.id_].l, cur.l_, m),
            Cursor(this, node[cur.id_].r, m, cur.r_)
        };
    }

    int set(int t, int k, const T& x) { return change<false>(t, k, x); }
    int set(int k, const T& x) { return set(latest_version(), k, x); }
    int add(int t, int k, const T& x) { return change<true>(t, k, x); }
    int add(int k, const T& x) { return add(latest_version(), k, x); }

    T query(int t, int a, int b) const {
        if (n == 0 || b <= a || b <= 0 || n <= a) return M::e();
        return query_(root[t], a, b);
    }
    T query(int a, int b) const { return query(latest_version(), a, b); }

    T all_query(int t) const { return node[root[t]].val; }
    T all_query() const { return all_query(latest_version()); }
    T get(int k) const { return get(latest_version(), k); }

    T get(int t, int k) const {
        if(n == 0) return M::e();
        int id = root[t], l = 0, r = n;
        while(r-l > 1){
            int m = l + ((r - l) >> 1);
            if(k < m){
                id = node[id].l;
                r = m;
            }else{
                id = node[id].r;
                l = m;
            }
        }
        return node[id].val;
    }
    T operator[](const int &k) const { return get(latest_version(), k); }

    template<class F>
    int search_right(int t, int l, F cond) const {
        T acc = M::e();
        return search_right_(root[t], l, 0, n, acc, cond);
    }
    template<class F>
    int search_right(int l, F cond) const {
        return search_right(latest_version(), l, std::move(cond));
    }

    template<class F>
    int search_left(int t, int r, F cond) const {
        T acc = M::e();
        return search_left_(root[t], r, 0, n, acc, cond);
    }
    template<class F>
    int search_left(int r, F cond) const {
        return search_left(latest_version(), r, std::move(cond));
    }

private:
    template<class F>
    int search_right_(int id, int a, int l, int r, T &acc, F &cond) const {
        if(r <= a) return n;
        if(a <= l){
            T next = M::f(acc, node[id].val);
            if(cond(next)){
                acc = std::move(next);
                return n;
            }
            if(r-l == 1) return l;
        }
        int m = l + ((r - l) >> 1);
        int result = search_right_(node[id].l, a, l, m, acc, cond);
        if(result != n) return result;
        return search_right_(node[id].r, a, m, r, acc, cond);
    }

    template<class F>
    int search_left_(int id, int a, int l, int r, T &acc, F &cond) const {
        if(a <= l) return 0;
        if(r <= a){
            T next = M::f(node[id].val, acc);
            if(cond(next)){
                acc = std::move(next);
                return 0;
            }
            if(r-l == 1) return r;
        }
        int m = l + ((r - l) >> 1);
        int result = search_left_(node[id].r, a, m, r, acc, cond);
        if(result != 0) return result;
        return search_left_(node[id].l, a, l, m, acc, cond);
    }

    int make_node(const T &v, int l, int r){
        node.push_back({v, l, r});
        return node.size()-1;
    }

    int build(int l, int r, const vector<T> &v){
        if(l+1 == r) return make_node(v[l], -1, -1);
        int m = l + ((r - l) >> 1);
        int ll = build(l, m, v), rr = build(m, r, v);
        return make_node(M::f(node[ll].val, node[rr].val), ll, rr);
    }

    template<bool Add>
    int append_path(int id, int k, const T& x) {
        struct Step {
            T val;
            int other;
            bool right;
        };
        Step path[numeric_limits<int>::digits];
        int l = 0, r = n, depth = 0;
        while (r - l > 1) {
            int m = l + ((r - l) >> 1);
            int a = node[id].l, b = node[id].r;
            bool right = k >= m;
            int other = right ? a : b;
            path[depth++] = {node[other].val, other, right};
            id = right ? b : a;
            if (right) l = m;
            else r = m;
        }
        T next = Add ? M::f(node[id].val, x) : x;
        id = node.size();
        size_t need = node.size() + depth + 1;
        if (need > node.capacity()) {
            size_t cap = max<size_t>(1, node.capacity());
            while (cap < need) cap <<= 1;
            node.reserve(cap);
        }
        node.resize(need);
        node[id] = {next, -1, -1};
        while (depth) {
            auto [y, other, right] = path[--depth];
            next = right ? M::f(y, next) : M::f(next, y);
            node[id + 1] = {next, right ? other : id, right ? id : other};
            ++id;
        }
        return id;
    }

    template<bool Add>
    int change(int t, int k, const T& x) {
        int id = root[t];
        if (n) {
            if constexpr (is_trivial_v<T> && is_default_constructible_v<T> &&
                          is_copy_assignable_v<T> && sizeof(T) <= 16) {
                id = append_path<Add>(id, k, x);
            } else {
                id = update_<Add>(id, k, x, 0, n);
            }
        }
        root.push_back(id);
        return latest_version();
    }

    template<bool Add>
    int update_(int id, int k, const T& x, int l, int r) {
        if (l + 1 == r) {
            if constexpr (Add) return make_node(M::f(node[id].val, x), -1, -1);
            else return make_node(x, -1, -1);
        }
        int m = l + ((r - l) >> 1);
        int a = node[id].l, b = node[id].r;
        if (k < m) a = update_<Add>(a, k, x, l, m);
        else b = update_<Add>(b, k, x, m, r);
        return make_node(M::f(node[a].val, node[b].val), a, b);
    }

    template<bool Suffix>
    void advance_boundary(int& id, int end, int& l, int& r, T& acc) const {
        int m = l + ((r - l) >> 1);
        if (Suffix ? end < m : end <= m) {
            if constexpr (Suffix) acc = M::f(node[node[id].r].val, acc);
            id = node[id].l;
            r = m;
        } else {
            if constexpr (!Suffix) acc = M::f(acc, node[node[id].l].val);
            id = node[id].r;
            l = m;
        }
    }

    T query_(int id, int a, int b) const {
        int l = 0, r = n;
        for (;;) {
            if (id == empty_id || (a <= l && r <= b)) return node[id].val;
            int m = l + ((r - l) >> 1);
            if (b <= m) {
                id = node[id].l;
                r = m;
            } else if (m <= a) {
                id = node[id].r;
                l = m;
            } else {
                int i = node[id].l, j = node[id].r;
                int u = m, v = m;
                T x = M::e(), y = M::e();
                while (i != empty_id && j != empty_id && l < a && b < r) {
                    advance_boundary<true>(i, a, l, u, x);
                    advance_boundary<false>(j, b, v, r, y);
                }
                while (i != empty_id && l < a) advance_boundary<true>(i, a, l, u, x);
                while (j != empty_id && b < r) advance_boundary<false>(j, b, v, r, y);
                return M::f(M::f(node[i].val, x), M::f(y, node[j].val));
            }
        }
    }
};

#endif

/**
 * @brief 永続セグメント木
 */
