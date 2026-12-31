#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_RADIX_ORDERED_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_RADIX_ORDERED_SET_CPP

class RadixOrderedSet {
    static constexpr int w = 5, branch_size = 1 << w;
    static constexpr int leaf_bits = 6, leaf_size = 1 << leaf_bits, depth = (31 - leaf_bits) / w;

    struct Branch;
    struct Node {
        unique_ptr<Branch> branch;
        unique_ptr<int[]> keys;
        unsigned long long bits = 0;
        short n = 0, cap = 0;
        bool dense = false;

        void fit(int size) {
            if (size <= cap) return;
            cap = size <= 8 ? 8 : (size + 15) / 16 * 16;
            unique_ptr<int[]> a(new int[cap + 1]);
            if (n) copy_n(keys.get(), n, a.get());
            fill(a.get() + n, a.get() + cap, INT_MAX);
            keys = std::move(a);
        }

        int lower(int x) const {
            if (!n) return 0;
            if (n <= 4) return (keys[0] < x) + (keys[1] < x) + (keys[2] < x) + (keys[3] < x);
            if (dense) return bitset<leaf_size>(bits & ((1ULL << (x & (leaf_size - 1))) - 1)).count();
            int i = 0;
            for (int j = 0; j < cap; ++j) i += keys[j] < x;
            return i;
        }
    };
    struct Branch {
        int shift = leaf_bits, base;
        int count[branch_size]{};
        int total = 0;
        mutable int end[branch_size + 1]{};
        mutable bool dirty = false;
        Node child[branch_size];

        Branch(int a, int b) {
            while (shift + w < 31 && ((a ^ b) >> (shift + w)) != 0) shift += w;
            base = (a >> shift) & -branch_size;
            if (shift == leaf_bits) for (auto& p : child) p.dense = true;
        }

        int index(int x) const { return (x >> shift) - base; }

        void sync() const {
            if (dirty) {
                partial_sum(count, count + branch_size, end + 1);
                dirty = false;
            }
        }

        int order(int& k) const {
            sync();
            int i = 0;
            for (int j = 1; j <= branch_size; ++j) i += end[j] <= k;
            k -= end[i];
            return i;
        }

        int prefix(int i) const {
            sync();
            return end[i];
        }

        void add(int i, int d) {
            dirty = true;
            count[i] += d;
            total += d;
        }
    };
    Node root;
    int length = 0;

    static void build(Node& p, const int* a, int n) {
        if (n <= leaf_size) {
            if (p.dense) for (int i = 0; i < n; ++i) p.bits |= 1ULL << (a[i] & (leaf_size - 1));
            p.fit(n);
            copy_n(a, n, p.keys.get());
            p.n = n;
            return;
        }
        p.branch = make_unique<Branch>(a[0], a[n - 1]);
        auto& b = *p.branch;
        int i = 0;
        for (int j = 0; j < branch_size; ++j) {
            int l = i;
            while (i < n && b.index(a[i]) == j) ++i;
            b.add(j, i - l);
            if (i > l) build(b.child[j], a + l, i - l);
        }
        p.keys.reset();
        p.n = p.cap = 0;
    }

    template<bool add>
    bool update(int x) {
        struct Step { Branch* b; int i; };
        Step path[depth];
        int h = 0;
        Node* t = &root;
        while (t->branch) {
            int i = t->branch->index(x);
            if (unsigned(i) >= branch_size) {
                if constexpr (!add) return false;
                int anchor = t->branch->base << t->branch->shift;
                auto parent = make_unique<Branch>(anchor, x);
                int j = parent->index(anchor);
                parent->add(j, t->branch->total);
                parent->child[j] = std::move(*t);
                t->branch = std::move(parent);
                i = t->branch->index(x);
            }
            assert(h < depth);
            path[h++] = {t->branch.get(), i};
            t = &t->branch->child[i];
        }
        Node& p = *t;
        int i = p.n && x > p.keys[p.n - 1] ? p.n : p.lower(x);
        if ((i < p.n && p.keys[i] == x) == add) return false;
        if (p.dense) p.bits ^= 1ULL << (x & (leaf_size - 1));
        if constexpr (add) {
            if (p.n < leaf_size) p.fit(p.n + 1);
            auto a = p.keys.get();
            copy_backward(a + i, a + p.n, a + p.n + 1);
            a[i] = x;
            if (++p.n > leaf_size) build(p, a, p.n);
        } else {
            auto a = p.keys.get();
            copy(a + i + 1, a + p.n, a + i);
            a[--p.n] = INT_MAX;
        }
        while (h) {
            auto [b, i] = path[--h];
            b->add(i, add ? 1 : -1);
            if (!add && !b->count[i]) b->child[i].branch.reset();
        }
        return true;
    }

    static int at(const Node* p, int k) {
        while (p->branch) {
            const auto& b = *p->branch;
            int i = b.order(k);
            p = &b.child[i];
        }
        return p->keys[k];
    }

    template<bool before>
    int neighbor(int x) const {
        const Node* p = &root;
        const Node* alt = nullptr;
        int k = 0;
        while (p->branch) {
            const auto& b = *p->branch;
            int i = b.index(x);
            if (unsigned(i) >= branch_size) {
                if ((i >= branch_size) == before) return at(p, before ? b.total - 1 : 0);
                return alt ? at(alt, k) : -1;
            }
            int bound = b.prefix(i + !before);
            if (before ? bound > 0 : bound < b.total) {
                alt = p;
                k = bound - before;
            }
            p = &b.child[i];
        }
        const auto& a = p->keys;
        int i = p->lower(x);
        if (before && (i == p->n || a[i] != x)) --i;
        if (i >= 0 && i < p->n) return a[i];
        return alt ? at(alt, k) : -1;
    }

public:
    RadixOrderedSet() = default;

    RadixOrderedSet(RadixOrderedSet&& other) noexcept { *this = std::move(other); }
    RadixOrderedSet& operator=(RadixOrderedSet&& other) noexcept {
        swap(root, other.root);
        swap(length, other.length);
        return *this;
    }

    explicit RadixOrderedSet(const vector<int>& a) {
        if (a.empty()) return;
        assert(a[0] >= 0 && a.size() <= size_t(INT_MAX));
        if (adjacent_find(a.begin(), a.end(), greater_equal<int>()) == a.end()) {
            length = a.size();
            build(root, a.data(), length);
        } else for (int x : a) insert(x);
    }

    int size() const { return length; }
    bool empty() const { return length == 0; }

    bool insert(int x) {
        assert(x >= 0 && (length < INT_MAX || contains(x)));
        if (!update<true>(x)) return false;
        ++length;
        return true;
    }

    bool erase(int x) {
        if (empty() || x < 0 || !update<false>(x)) return false;
        --length;
        if (!length) root.branch.reset();
        return true;
    }

    bool contains(int x) const {
        if (x < 0) return false;
        const Node* p = &root;
        while (p->branch) {
            int i = p->branch->index(x);
            if (unsigned(i) >= branch_size) return false;
            p = &p->branch->child[i];
        }
        if (p->dense) return (p->bits >> (x & (leaf_size - 1))) & 1;
        int i = p->lower(x);
        return i < p->n && p->keys[i] == x;
    }

    int order_of_key(int x) const {
        if (x <= 0) return 0;
        int rank = 0;
        const Node* p = &root;
        while (p->branch) {
            const auto& b = *p->branch;
            int i = b.index(x);
            if (i < 0) return rank;
            if (i >= branch_size) return rank + b.total;
            rank += b.prefix(i);
            p = &b.child[i];
        }
        return rank + p->lower(x);
    }

    int find_by_order(int k) const { return k < 0 || k >= length ? -1 : at(&root, k); }
    int prev(int x) const { return x < 0 ? -1 : neighbor<true>(x); }
    int next(int x) const { return neighbor<false>(max(0, x)); }
};

#endif

/**
 * @brief 非負整数の順序集合
 */
