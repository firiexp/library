#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_WEIGHTED_RANGE_CHMAX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_WEIGHTED_RANGE_CHMAX_CPP

class WeightedRangeChmax {
    using U = uint32_t;
    struct Update {
        U l, r, value, floor;
    };

    struct Node {
        U low, second, weight;
    };

    static Node merge(Node a, Node b) {
        if (a.low > b.low) swap(a, b);
        if (a.low == b.low) {
            a.weight += b.weight;
            if (!a.second || (b.second && b.second < a.second)) a.second = b.second;
        } else if (!a.second || b.low < a.second) {
            a.second = b.low;
        }
        return a;
    }

    static uint64_t extend(Node* t, U l, U r, const Update& p) {
        if (t->low >= p.value) return 0;
        if (p.l <= l && r <= p.r && (!t->second || p.value < t->second)) {
            uint64_t delta = p.value - max(p.floor, t->low);
            t->low = p.value;
            return delta * t->weight;
        }
        U m = l + (r - l) / 2;
        auto x = t + 1, y = t + 2 * (m - l);
        x->low = max(x->low, t->low);
        y->low = max(y->low, t->low);
        uint64_t delta = 0;
        if (p.l < m) delta += extend(x, l, m, p);
        if (m < p.r) delta += extend(y, m, r, p);
        *t = merge(*x, *y);
        return delta;
    }

    static void build(Node* t, U l, U r, const vector<U>& weights) {
        if (r - l == 1) {
            t->weight = weights[l];
            return;
        }
        U m = l + (r - l) / 2;
        auto x = t + 1, y = t + 2 * (m - l);
        build(x, l, m, weights);
        build(y, m, r, weights);
        t->weight = x->weight + y->weight;
    }

    U n;
    vector<Node> tree;

public:
    explicit WeightedRangeChmax(const vector<U>& weights)
        : n(weights.size()), tree(2 * weights.size()) {
        if (n) build(tree.data(), 0, n, weights);
    }

    uint64_t chmax(U l, U r, U value, U floor = 0) {
        if (l >= r) return 0;
        return extend(tree.data(), 0, n, {l, r, value, min(value, floor)});
    }
};

#endif

/**
 * @brief 区間 chmax と重み付き和の増分
 */
