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
}

#endif

/**
 * @brief セグメント木の区間分解
 */
