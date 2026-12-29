#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_SEGMENT_RANGE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_SEGMENT_RANGE_CPP

namespace segment_tree_detail {

inline int highest(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
    return numeric_limits<unsigned>::digits - 1 - __builtin_clz(x);
#else
    int h = 0;
    while (x /= 2) ++h;
    return h;
#endif
}

inline int capacity(size_t n) {
    assert(n <= size_t(numeric_limits<int>::max() / 4) + 1);
    return n <= 1 ? 1 : int(2u << highest(unsigned(n - 1)));
}

struct Range {
    struct Side {
        unsigned node, length;

        unsigned pop() {
#if defined(__GNUC__) || defined(__clang__)
            unsigned k = node >> __builtin_ctz(length);
            length &= length - 1;
            return k;
#else
            while (!(length & 1)) {
                length /= 2;
                node /= 2;
            }
            --length;
            return node;
#endif
        }
    };

    int split;
    Side left, right;

    Range(unsigned a, unsigned b) {
        assert(0 < a && a < b);
        split = highest(a ^ b);
        unsigned mid = b & -(1u << split);
        left = {a - 1, mid - a};
        right = {b, b - mid};
    }

    static int lowest(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctz(x);
#else
        return highest(x & -x);
#endif
    }

    template<class F>
    pair<int, int> push(int height, F eval) const {
        unsigned a = left.node + 1, b = right.node;
        int ha = lowest(left.length), hb = lowest(b);
        for (int i = height; i > ha; --i) eval(a >> i);
        for (int i = height < split ? height : split; i > hb; --i) eval((b - 1) >> i);
        return {ha, hb};
    }

    template<class F>
    void visit(int &height, F apply) {
        int level = highest(left.length | right.length);
        if (height < level) height = level;
        while (left.length) apply(left.pop() + 1);
        while (right.length) apply(right.pop() - 1);
    }

    template<class M>
    typename M::T fold(const vector<typename M::T> &seg) {
        typename M::T first = seg[left.pop() + 1];
        if (!right.length) {
            while (left.length) first = M::f(first, seg[left.pop() + 1]);
            return first;
        }
        typename M::T last = seg[right.pop() - 1];
        while (left.length && right.length) {
            first = M::f(first, seg[left.pop() + 1]);
            last = M::f(seg[right.pop() - 1], last);
        }
        while (left.length) first = M::f(first, seg[left.pop() + 1]);
        while (right.length) last = M::f(seg[right.pop() - 1], last);
        return M::f(first, last);
    }
};

template<bool Right, class M, class F, class Eval>
inline int boundary(const vector<typename M::T> &seg, unsigned sz, int n, int pos,
                    F &cond, int height, Eval eval) {
    if (pos == (Right ? n : 0)) return pos;
    constexpr unsigned child = Right ? 0 : 1;
    unsigned at = sz + pos;
    Range::Side side{Right ? at - 1 : at, Right ? sz - pos : unsigned(pos)};
    int stop = Range::lowest(side.length);
    for (int h = height; h > stop; --h) eval((at - child) >> h);
    typename M::T value = M::e();
    auto product = [&](unsigned k) {
        if constexpr (Right) return M::f(value, seg[k]);
        else return M::f(seg[k], value);
    };
    do {
        unsigned i = Right ? side.pop() + 1 : side.pop() - 1;
        typename M::T next = product(i);
        if (!cond(next)) {
            while (i < sz) {
                if (i >= (sz >> height)) eval(i);
                i = 2 * i + child;
                next = product(i);
                if (cond(next)) {
                    value = std::move(next);
                    i ^= 1;
                }
            }
            return i - sz + child;
        }
        value = std::move(next);
    } while (side.length);
    return Right ? n : 0;
}
}

#endif

/**
 * @brief セグメント木の区間分解
 */
