#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_INVERSIONS_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_INVERSIONS_CPP

#include "../segmenttree/binaryindexedtree.cpp"

namespace static_range_inversions_detail {
template<class T>
inline int compress(const vector<T>& a, vector<int>& rank) {
    int n = a.size();
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    if constexpr (is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8) {
        using U = unsigned long long;
        T lo = a[0], hi = lo;
        for (T x : a) {
            lo = min(lo, x);
            hi = max(hi, x);
        }
        U span = U(hi) - U(lo);
        if (span < unsigned(min(n, 512))) {
            for (int i = 0; i < n; ++i) rank[i] = U(a[i]) - U(lo);
            return int(span) + 1;
        }
        int bits = n < 65536 ? 11 : 16;
        unsigned mask = (1U << bits) - 1;
        vector<int> count(mask + 1);
        for (int s = 0; span; s += bits, span >>= bits) {
            auto digit = [&](T x) { return (U(x) - U(lo)) >> s & mask; };
            int size = span > mask ? mask + 1 : span + 1;
            fill_n(count.begin(), size, 0);
            for (T x : a) ++count[digit(x)];
            int pos = 0;
            for (int i = 0; i < size; ++i) pos += exchange(count[i], pos);
            for (int i : order) rank[count[digit(a[i])]++] = i;
            order.swap(rank);
        }
    } else {
        stable_sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
    }
    int width = 256, total = 0;
    while (2LL * width * width < n) width *= 2;
    for (int i = 0; i < n;) {
        int end = i + min(n - i, width);
        if (end - i == width && !(a[order[i]] < a[order[end - 1]])) {
            while (n - end >= width && !(a[order[i]] < a[order[end + width - 1]])) end += width;
            total += width;
            while (i < end) rank[order[i++]] = total - 1;
        } else {
            while (i < end) rank[order[i++]] = total++;
        }
    }
    return total;
}

template<class Count>
struct PrefixCounts {
    int shift;
    static constexpr bool flat = is_same_v<Count, int>;
    static constexpr bool byte = is_same_v<Count, uint8_t>;
    vector<int> whole;
    vector<Count> part;

    PrefixCounts(int kinds, int shift)
        : shift(shift), whole((kinds >> shift) + 1), part(size_t(kinds) + (byte ? 256 : 1)) {}

    template<class V>
    static void inc(vector<V> &v, int l, int r) {
        int i = l;
        constexpr int width = 32 / sizeof(V);
        for (; i <= r - width; i += width) {
            for (int j = 0; j < width; ++j) ++v[i + j];
        }
        for (; i < r; ++i) ++v[i];
    }

    void add(int x) {
        if constexpr (flat) {
            inc(part, x + 1, part.size());
            return;
        }
        int block = (x >> (byte ? 8 : shift)) + 1;
        int end = byte ? block * 256 : int(min(part.size(), (size_t)block << shift));
        inc(part, x + 1, end);
        inc(whole, block, whole.size());
    }

    int less(int x) const {
        if constexpr (flat) return part[x];
        return whole[x >> (byte ? 8 : shift)] + part[x];
    }
};
}

template<class T>
inline vector<long long> static_range_inversions(const vector<T>& a, const vector<pair<int, int>>& ranges) {
    assert(a.size() < ~0U / 2 && ranges.size() <= ~0U / 2);
    int n = a.size(), q = ranges.size();
    if (!q) return {};
    vector<long long> ans(q);
    if (1LL * n * n <= 2LL * q) {
        vector<long long> table(size_t(n) * (n + 1));
        for (int l = n - 2; l >= 0; --l) {
            long long *row = table.data() + size_t(l) * (n + 1);
            int less = 0;
            for (int r = l + 1; r < n; ++r) {
                less += a[r] < a[l];
                row[r + 1] = row[n + r + 2] + less;
            }
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r] = ranges[i];
            assert(0 <= l && l <= r && r <= n);
            if (l < r) ans[i] = table[size_t(l) * (n + 1) + r];
        }
        return ans;
    }
    struct Query {
        int l, r, no;
    };
    vector<Query> queries;
    queries.reserve(q);
    int lmin = n, lmax = 0, rmin = n, rmax = 0;
    for (int id = 0; id < q; ++id) {
        auto [l, r] = ranges[id];
        assert(0 <= l && l <= r && r <= n);
        if (r - l < 2) continue;
        lmin = min(lmin, l);
        lmax = max(lmax, l);
        rmin = min(rmin, r);
        rmax = max(rmax, r);
        queries.push_back({l, r, id});
    }
    if (queries.empty() || is_sorted(a.begin(), a.end())) return ans;
    if (is_sorted(a.rbegin(), a.rend())) {
        vector<int> end(n);
        vector<long long> equal(n + 1);
        for (int i = 0, j; i < n; i = j) {
            j = i + 1;
            while (j < n && !(a[j] < a[i])) ++j;
            for (int k = i; k < j; ++k) {
                end[k] = j;
                equal[k + 1] = equal[k] + k - i;
            }
        }
        for (auto [l, r, id] : queries) {
            long long cross = (equal[l + 1] - equal[l]) * (min(r, end[l]) - l);
            ans[id] = 1LL * (r - l) * (r - l - 1) / 2 - (equal[r] - equal[l] - cross);
        }
        return ans;
    }
    if (lmin != lmax || rmin != rmax) {
        int width = max(1, int(1.2 * sqrt(double(lmax - lmin + 1) * (rmax - rmin + 1) / queries.size())));
        vector<int> start(n + 1);
        vector<Query> tmp(queries.size());
        auto buckets = [&](int m, auto key) {
            fill_n(start.begin(), m, 0);
            for (auto p : queries) ++start[key(p)];
            int sum = 0;
            for (int i = 0; i < m; ++i) sum += exchange(start[i], sum);
            for (auto p : queries) tmp[start[key(p)]++] = p;
            queries.swap(tmp);
        };
        buckets(n + 1, [&](Query p) { return p.l / width % 2 ? n - p.r : p.r; });
        buckets((n - 1) / width + 1, [&](Query p) { return p.l / width; });
    }
    vector<int> rank(n);
    int kinds = static_range_inversions_detail::compress(a, rank);
    long long moves = 0;
    int l = 0, r = 0;
    for (auto [u, v, id] : queries) {
        moves += abs(l - u) + (long long)abs(r - v);
        l = u;
        r = v;
    }
    l = r = 0;
    int shift = 1;
    while ((2LL << (2 * shift)) < kinds) ++shift;
    if (kinds > 512) shift = max(shift, 8);
    long long table_work = 1LL * n * ((1 << shift) + (kinds >> shift));
    long long bit_limit = max(8LL * n, table_work / (8 * shift));
    if (moves <= bit_limit) {
        BIT<int> bit(kinds);
        long long inv = 0;
        int len = 0;
        auto change = [&](int i, int delta, bool left) {
            int x = rank[i];
            inv += delta * (left ? bit.sum(x) : len - bit.sum(x + 1));
            bit.add(x, delta);
            len += delta;
        };
        for (auto [u, v, id] : queries) {
            while (l > u) change(--l, 1, true);
            while (r < v) change(r++, 1, false);
            while (l < u) change(l++, -1, true);
            while (r > v) change(--r, -1, false);
            ans[id] = inv;
        }
        return ans;
    }

    int m = queries.size();
    vector<int> left(n + 1, -1), right(n + 1, -1), next_left(m), next_right(m);
    for (int k = 0; k < m; ++k) {
        auto [u, v, id] = queries[k];
        if (l != u) next_left[k] = exchange(left[r], k);
        if (r != v) next_right[k] = exchange(right[u], k);
        l = u;
        r = v;
    }

    vector<long long> increasing(n + 1), decreasing(n + 1);
    auto process = [&](auto sentinel) {
        static_range_inversions_detail::PrefixCounts<decltype(sentinel)> counts(kinds, shift);
        for (int i = 1; i <= n; ++i) {
            int x = rank[i - 1];
            increasing[i] = increasing[i - 1] + counts.less(x);
            decreasing[i] = decreasing[i - 1] + i - 1 - counts.less(x + 1);
            counts.add(x);
            auto apply = [&](int head, const vector<int>& next, bool greater) {
                for (int k = head; k != -1; k = next[k]) {
                    const auto &cur = queries[k];
                    int id = cur.no;
                    Query prev = k ? queries[k - 1] : Query{};
                    int from = greater ? prev.r : prev.l;
                    int to = greater ? cur.r : cur.l;
                    int first = min(from, to), last = max(from, to);
                    long long count = 0;
                    for (int j = first; j < last; ++j) count += counts.less(rank[j] + greater);
                    if (greater) count = 1LL * i * (last - first) - count;
                    ans[id] += from < to ? count : -count;
                }
            };
            apply(left[i], next_left, false);
            apply(right[i], next_right, true);
        }
    };
    if (kinds <= 512) process(int{});
    else if (shift <= 8) process(uint8_t{});
    else process(uint16_t{});
    long long cross = 0;
    for (auto [u, v, id] : queries) {
        cross += ans[id];
        ans[id] = decreasing[v] + increasing[u] - cross;
    }
    return ans;
}

#endif

/**
 * @brief 静的区間の転倒数
 */
