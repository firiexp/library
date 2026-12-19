#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_RADIX_ORDERED_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_RADIX_ORDERED_SET_CPP

class RadixOrderedSet {
    struct Branch;
    struct Node {
        vector<int> keys;
        unique_ptr<Branch> branch;
    };
    struct Branch {
        int count[32] = {};
        Node child[32];
        int shift = 6, base;

        Branch(int a, int b) {
            while (((a ^ b) >> (shift + 5)) != 0) shift += 5;
            base = (a >> shift) & ~31;
        }

        int index(int x) const { return (x >> shift) - base; }
    };
    Node root;
    int length = 0;

    static void split(Node& p) {
        p.branch = make_unique<Branch>(p.keys.front(), p.keys.back());
        auto& b = *p.branch;
        for (int x : p.keys) ++b.count[b.index(x)];
        auto it = p.keys.begin();
        for (int i = 0; i < 32; ++i) {
            b.child[i].keys.assign(it, it + b.count[i]);
            it += b.count[i];
        }
        vector<int>().swap(p.keys);
    }

    template<bool add>
    static bool update(Node& p, int x) {
        if (!p.branch) {
            auto& a = p.keys;
            auto it = a.end();
            if (!a.empty() && x <= a.back()) {
                it = x == a.back() ? a.end() - 1 : lower_bound(a.begin(), a.end(), x);
            }
            if constexpr (add) {
                if (it != a.end() && *it == x) return false;
                a.insert(it, x);
                if (a.size() > 64) split(p);
            } else {
                if (it == a.end() || *it != x) return false;
                a.erase(it);
            }
            return true;
        }
        int i = p.branch->index(x);
        if (i < 0 || i >= 32) {
            if (!add) return false;
            int anchor = p.branch->base << p.branch->shift;
            auto parent = make_unique<Branch>(anchor, x);
            int j = parent->index(anchor);
            parent->count[j] = accumulate(p.branch->count, p.branch->count + 32, 0);
            parent->child[j] = move(p);
            p.branch = move(parent);
            i = p.branch->index(x);
        }
        auto& b = *p.branch;
        if (!update<add>(b.child[i], x)) return false;
        b.count[i] += add ? 1 : -1;
        if (!add && !b.count[i]) b.child[i].branch.reset();
        return true;
    }

public:
    RadixOrderedSet() = default;

    explicit RadixOrderedSet(const vector<int>& a) {
        for (int x : a) insert(x);
    }

    int size() const { return length; }
    bool empty() const { return length == 0; }

    bool insert(int x) {
        assert(x >= 0);
        if (!update<true>(root, x)) return false;
        ++length;
        return true;
    }

    bool erase(int x) {
        if (empty() || x < 0 || !update<false>(root, x)) return false;
        --length;
        if (!length) root.branch.reset();
        return true;
    }

    bool contains(int x) const {
        if (x < 0) return false;
        const Node* p = &root;
        while (p->branch) {
            int i = p->branch->index(x);
            if (i < 0 || i >= 32) return false;
            p = &p->branch->child[i];
        }
        return binary_search(p->keys.begin(), p->keys.end(), x);
    }

    int order_of_key(int x) const {
        if (x <= 0) return 0;
        int rank = 0, size = length;
        const Node* p = &root;
        while (p->branch) {
            const auto& b = *p->branch;
            int i = b.index(x);
            if (i < 0) return rank;
            if (i >= 32) return rank + size;
            size = b.count[i];
            rank = accumulate(b.count, b.count + i, rank);
            p = &b.child[i];
        }
        return rank + (lower_bound(p->keys.begin(), p->keys.end(), x) - p->keys.begin());
    }

    int find_by_order(int k) const {
        if (k < 0 || k >= length) return -1;
        const Node* p = &root;
        while (p->branch) {
            const auto& b = *p->branch;
            int i = 0;
            while (k >= b.count[i]) k -= b.count[i++];
            p = &b.child[i];
        }
        return p->keys[k];
    }

    int prev(int x) const {
        if (empty() || x < 0) return -1;
        return find_by_order((x == INT_MAX ? length : order_of_key(x + 1)) - 1);
    }

    int next(int x) const {
        if (empty()) return -1;
        return find_by_order(order_of_key(x));
    }
};

#endif

/**
 * @brief 非負整数の順序集合
 */
