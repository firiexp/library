#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_SUM_LEQ_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_SUM_LEQ_CPP

#include "../segmenttree/binaryindexedtree.cpp"
#include "../wavelet_matrix/weighted_wavelet_matrix.cpp"

namespace static_range_sum_leq_detail {
template<class T>
struct Ranks {
    using U = make_unsigned_t<T>;
    vector<T> values;
    vector<int> index, bucket_end;
    int shift = 0;

    static U offset(T x, T base) { return U(x) - U(base); }

    explicit Ranks(const vector<T>& a) {
        if (a.empty()) return;
        auto [first, last] = minmax_element(a.begin(), a.end());
        T low = *first, high = *last;
        if (low == high) {
            values.push_back(low);
            return;
        }
        index.resize(a.size());
        U width = offset(high, low);
        if (width <= a.size()) {
            bucket_end.resize(width + 1);
            for (T x : a) bucket_end[offset(x, low)] = 1;
            for (int i = 0; i <= (int)width; ++i) {
                if (bucket_end[i]) values.push_back(low + i);
                bucket_end[i] = values.size();
            }
            for (size_t i = 0; i < a.size(); ++i) index[i] = bucket_end[offset(a[i], low)] - 1;
        } else {
            wavelet_matrix_detail::compress_values(a, index, values);
            while ((uint64_t(width) >> shift) > values.size() * 2) ++shift;
            bucket_end.resize((width >> shift) + 1);
            for (T x : values) ++bucket_end[offset(x, low) >> shift];
            partial_sum(bucket_end.begin(), bucket_end.end(), bucket_end.begin());
        }
    }

    int upper(T x) const {
        if (x < values.front()) return 0;
        if (x >= values.back()) return values.size();
        size_t b = offset(x, values.front()) >> shift;
        if (!shift) return bucket_end[b];
        int l = b ? bucket_end[b - 1] : 0, r = bucket_end[b];
        if (r == l + 1) return l + (values[l] <= x);
        return upper_bound(values.begin() + l, values.begin() + r, x) - values.begin();
    }
};

template<class Sum>
struct CountSum {
    int count;
    Sum sum;
    CountSum(int count = 0, Sum sum = {}) : count(count), sum(sum) {}
    CountSum& operator+=(const CountSum& other) {
        count += other.count;
        sum += other.sum;
        return *this;
    }
    CountSum operator-(const CountSum& other) const {
        return {count - other.count, sum - other.sum};
    }
};

template<class Sum, class T, class Next>
vector<CountSum<Sum>> sweep(const vector<T>& a, const Ranks<T>& rank, int q, Next& next) {
    using Item = CountSum<Sum>;
    int n = a.size(), m = rank.values.size();
    vector<Item> ans(q);
    vector<pair<int, int>> ranges(q);
    vector<int> head(m + 1, -1), link(n + q);
    vector<Sum> prefix;
    int limit = 0;
    for (int i = 0; i < q; ++i) {
        auto [l, r, x] = next();
        assert(0 <= l && l <= r && r <= n);
        if (l == r) continue;
        int k = rank.upper(x);
        if (k == 0) continue;
        if (k == m) {
            if (prefix.empty()) {
                prefix.resize(n + 1);
                for (int j = 0; j < n; ++j) prefix[j + 1] = prefix[j] + Sum(a[j]);
            }
            ans[i] = {r - l, prefix[r] - prefix[l]};
            continue;
        }
        ranges[i] = {l, r};
        limit = max(limit, k);
        link[n + i] = head[k];
        head[k] = n + i;
    }
    for (int i = 0; i < n; ++i) {
        int k = rank.index[i] + 1;
        link[i] = head[k];
        head[k] = i;
    }

    BIT<Item> bit(n);
    for (int k = 1; k <= limit; ++k) {
        int id = head[k];
        while (id >= 0 && id < n) {
            bit.add(id, {1, Sum(a[id])});
            id = link[id];
        }
        for (; id >= 0; id = link[id]) {
            auto [l, r] = ranges[id - n];
            ans[id - n] = bit.sum(l, r);
        }
    }
    return ans;
}
}

template<class Sum = long long, class T, class Next, class Emit>
void static_range_sum_leq(const vector<T>& a, int q, Next next, Emit emit) {
    static_assert(is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8);
    assert(q >= 0);
    if (!q) return;
    int n = a.size();
    using Item = static_range_sum_leq_detail::CountSum<Sum>;
    vector<int> prefix;
    vector<Item> ans;
    WeightedWaveletMatrix<T, Sum> wm;
    static_range_sum_leq_detail::Ranks<T> rank(a);
    int m = rank.values.size();
    if (m <= 1) {
        T low = m ? rank.values.front() : T{};
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            int count = x < low ? 0 : r - l;
            Sum sum = Sum(low) * count;
            emit(count, sum);
        }
        return;
    }
    if (m > 512 && n > q / 8) {
        ans = static_range_sum_leq_detail::sweep<Sum>(a, rank, q, next);
    } else if (m > 8) {
        if constexpr (is_same_v<T, Sum>) wm.build_from_index(rank.index, rank.values, a);
        else wm.build_from_index(rank.index, rank.values, vector<Sum>(a.begin(), a.end()));
    } else {
        prefix.resize((size_t)m * (n + 1));
        for (int i = 0; i < n; ++i) {
            int* row = prefix.data() + (size_t)i * m;
            copy_n(row, m, row + m);
            ++row[m + rank.index[i]];
        }
    }

    auto get = [&](int i) -> Item {
        if (!ans.empty()) return ans[i];
        auto [l, r, x] = next();
        assert(0 <= l && l <= r && r <= n);
        int k = rank.upper(x);
        if (!k) return {};
        if (!prefix.empty()) {
            const int* left = prefix.data() + (size_t)l * m;
            const int* right = prefix.data() + (size_t)r * m;
            int count = 0;
            Sum sum{};
            for (int j = 0; j < k; ++j) {
                int c = right[j] - left[j];
                count += c;
                sum += Sum(rank.values[j]) * c;
            }
            return {count, sum};
        }
        auto [count, sum] = wm.count_sum_less_index(l, r, k);
        return {count, sum};
    };
    for (int i = 0; i < q; ++i) {
        auto [count, sum] = get(i);
        emit(count, sum);
    }
}

#endif

/**
 * @brief 上限付き区間和と個数
 */
