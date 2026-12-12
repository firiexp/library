#ifndef FIRIEXP_LIBRARY_MATH_GF2_RANGE_XOR_MAX_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_RANGE_XOR_MAX_CPP

template<class T>
vector<T> range_xor_max(const vector<T> &a, const vector<tuple<int, int, T>> &queries) {
    static_assert(is_integral_v<T> && is_unsigned_v<T> && !is_same_v<T, bool>);
    constexpr int B = numeric_limits<T>::digits;
    int n = a.size(), q = queries.size();
    vector<int> head(a.size() + 1, -1), next(q);
    for (int i = 0; i < q; ++i) {
        auto [l, r, x] = queries[i];
        assert(0 <= l && l <= r && r <= n);
        next[i] = head[r];
        head[r] = i;
    }
    array<T, B> basis{};
    array<int, B> pos;
    pos.fill(-1);
    vector<T> result(q);
    for (int r = 0;; ++r) {
        for (int i = head[r]; i != -1; i = next[i]) {
            auto [l, right, x] = queries[i];
            for (int b = B - 1; b >= 0; --b) {
                if (pos[b] >= l && !((x >> b) & 1)) x ^= basis[b];
            }
            result[i] = x;
        }
        if (r == n) break;
        T x = a[r];
        int index = r;
        for (int b = B - 1; b >= 0 && x; --b) {
            if (!((x >> b) & 1)) continue;
            if (index > pos[b]) {
                swap(index, pos[b]);
                swap(x, basis[b]);
            }
            if (index == -1) break;
            x ^= basis[b];
        }
    }
    return result;
}

#endif

/**
 * @brief 区間の部分集合による XOR の最大化
 */
