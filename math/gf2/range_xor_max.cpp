#ifndef FIRIEXP_LIBRARY_MATH_GF2_RANGE_XOR_MAX_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_RANGE_XOR_MAX_CPP

template<class T>
vector<T> range_xor_max(const vector<T> &a, const vector<tuple<int, int, T>> &queries) {
    static_assert(numeric_limits<T>::is_integer && !numeric_limits<T>::is_signed && !is_same_v<T, bool>);
    static_assert(numeric_limits<unsigned long long>::digits == 64);
    constexpr int B = numeric_limits<T>::digits;
    static_assert(B <= 128);
    assert(a.size() <= size_t(numeric_limits<int>::max()) && queries.size() <= size_t(numeric_limits<int>::max()));
    int n = a.size(), q = queries.size();
    auto highest = [](T x) {
        if constexpr (B > 64) {
            if (x >> 64) return 127 - __builtin_clzll(x >> 64);
        }
        return 63 - __builtin_clzll(x);
    };
    if (q == 0) return {};
    int begin = n, end = 0, longest = 0;
    for (auto [l, r, x] : queries) {
        assert(0 <= l && l <= r && r <= n);
        if (l < r) {
            begin = min(begin, l);
            end = max(end, r);
            longest = max(longest, r - l);
        }
    }
    vector<T> result(q);
    T support = 0;
    for (int i = begin; i < end; ++i) support |= a[i];
    if (!support) {
        for (int i = 0; i < q; ++i) result[i] = get<2>(queries[i]);
        return result;
    }
    array<T, B> basis{};
    array<int, B> pos{};
    T pivots = 0;
    auto reset = [&]() {
        basis.fill(0);
        pos.fill(n);
        pivots = 0;
    };
    auto add = [&](int index) {
        T x = a[index];
        while (x) {
            int b = highest(x);
            T y = basis[b];
            if (!y) {
                pos[b] = index;
                basis[b] = x;
                pivots |= T(1) << b;
                break;
            }
            if (index > pos[b]) {
                swap(index, pos[b]);
                basis[b] = x;
            }
            x ^= y;
        }
    };
    auto maximize = [&](int l, T x) {
        T mask = pivots;
        while (T missing = mask & ~x) {
            int b = highest(missing);
            if (pos[b] >= l) x ^= basis[b];
            mask &= (T(1) << b) - 1;
        }
        return x;
    };
    int span = end - begin;
    auto direct = [&]() {
        constexpr int stride = 4 * B;
        long long budget = span + 8LL * q;
        vector<int> full_left;
        if (longest >= stride && q > span / stride) {
            full_left.reserve(span / stride + 1);
            full_left.push_back(-1);
            for (int i = 1; i <= span / stride; ++i) {
                int r = begin + i * stride;
                reset();
                int l = r;
                while (l > r - 2 * B && pivots != support) add(--l);
                full_left.push_back(pivots == support ? l : full_left.back());
            }
        }
        auto covered = [&](int l, int r) {
            return l < r && !full_left.empty() && l <= full_left[(r - begin) / stride];
        };
        for (auto [l, r, x] : queries) if (!covered(l, r)) {
            budget -= min(2 * B, r - l);
            if (budget < 0) return false;
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = queries[i];
            if (l == r) result[i] = x;
            else if (covered(l, r)) result[i] = x | support;
            else {
                reset();
                int limit = max(l, r - 2 * B);
                while (r > limit && pivots != support) add(--r);
                if (pivots != support && r > l) return false;
                result[i] = pivots == support ? T(x | support) : maximize(l, x);
            }
        }
        return true;
    };
    if (direct()) return result;
    vector<int> head(size_t(span) + 1, -1), next(q);
    for (int i = 0; i < q; ++i) {
        auto [l, r, x] = queries[i];
        if (l == r) result[i] = x;
        else next[i] = exchange(head[r - begin], i);
    }
    reset();
    for (int r = begin; r < end; ++r) {
        add(r);
        int first = head[r - begin + 1];
        if (first == -1) continue;
        int full = pivots == support ? *min_element(pos.begin(), pos.end()) : -1;
        for (int i = first; i != -1; i = next[i]) {
            auto [l, right, x] = queries[i];
            result[i] = l <= full ? T(x | support) : maximize(l, x);
        }
    }
    return result;
}

#endif

/**
 * @brief 区間の部分集合による XOR の最大化
 */
