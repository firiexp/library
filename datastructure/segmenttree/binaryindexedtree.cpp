#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_BINARYINDEXEDTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_BINARYINDEXEDTREE_CPP

template<class T>
class BIT {
    vector<T> bit;
    int m, n;
public:
    BIT() : BIT(0) {}

    BIT(int n): bit(n), m(1), n(n) {
        assert(n >= 0);
        while (m < n) m <<= 1;
    }

    explicit BIT(const vector<T> &values): bit(values), m(1), n(values.size()) {
        while (m < n) m <<= 1;
        for (int i = 1; i <= n; ++i) {
            int parent = i + (i & -i);
            if (parent <= n) bit[parent - 1] += bit[i - 1];
        }
    }

    int size() const { return n; }

    T get(int k) const {
        assert(0 <= k && k < n);
        return sum(k, k + 1);
    }

    T operator[](int k) const { return get(k); }

    void set(int k, T x) {
        add(k, x - get(k));
    }

    T sum(int k) const {
        assert(0 <= k && k <= n);
        T ret = 0;
        for (; k > 0; k -= (k & -k)) ret += bit[k - 1];
        return ret;
    }

    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        T positive = 0, negative = 0;
        for (; r > l; r -= r & -r) positive += bit[r - 1];
        for (; l > r; l -= l & -l) negative += bit[l - 1];
        return positive - negative;
    }

    void add(int k, T x){
        assert(0 <= k && k < n);
        for (k++; k <= n; k += (k & -k)) bit[k - 1] += x;
    }

    void add_difference(int l, int r, T x) {
        assert(0 <= l && l <= n && 0 <= r && r <= n);
        if (l >= r) return;
        for (; l < r; l |= l + 1) bit[l] += x;
        l = min(l, n);
        for (; r < l; r |= r + 1) bit[r] -= x;
    }

    int lower_bound(T x) const {
        if (x <= 0) return 0;
        int i = 0;
        for (int j = m; j; j >>= 1) {
            if (i + j <= n && bit[i + j - 1] < x) x -= bit[i + j - 1], i += j;
        }
        return i;
    }
};

/**
 * @brief Binary Indexed Tree(BIT)
 */

#endif
