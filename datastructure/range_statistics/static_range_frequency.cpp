#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_FREQUENCY_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_FREQUENCY_CPP

template<class T>
class StaticRangeFrequency {
    static_assert(is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8);
    using U = unsigned long long;
    using Entry = pair<T, int>;
    static constexpr int small = 8;

    struct Dense {
        vector<U> bits;
        vector<int> prefix;

        int rank(int x) const {
            U mask = (1ULL << (x & 63)) - 1;
            return prefix[x >> 6] + __builtin_popcountll(bits[x >> 6] & mask);
        }
    };

    int n, shift = 63;
    T lo{}, hi{};
    U multiplier = (chrono::steady_clock::now().time_since_epoch().count() * 0x9e3779b97f4a7c15ULL) | 1;
    vector<int> start, prefix;
    vector<signed char> kind;
    vector<Entry> data;
    vector<Dense> dense;

    size_t bucket(T x) const {
        return ((U)x * multiplier) >> shift;
    }

    int rank(int base, int s, int x) const {
        int b = x >> s;
        int l = b ? prefix[base + b - 1] : base;
        int r = prefix[base + b];
        if (r - l > small)
            return lower_bound(data.begin() + l, data.begin() + r, Entry{data[base].first, x}) - data.begin();
        while (l < r && data[l].second < x) ++l;
        return l;
    }

    int build_bucket(int l, int r) {
        for (int i = l + 1; i < r; ++i) {
            if (data[i].first == data[l].first) continue;
            sort(data.begin() + l, data.begin() + r);
            return 0;
        }
        if (r - l >= (n - 1) / 64 + 1) {
            auto& d = dense.emplace_back();
            d.bits.resize(n / 64 + 1);
            d.prefix.resize(d.bits.size());
            for (int i = l; i < r; ++i) {
                int p = data[i].second;
                d.bits[p >> 6] |= 1ULL << (p & 63);
            }
            for (int b = 1; b < (int)d.bits.size(); ++b)
                d.prefix[b] = d.prefix[b - 1] + __builtin_popcountll(d.bits[b - 1]);
            return -(int)dense.size();
        }
        if (prefix.empty()) prefix.resize(n);
        int s = 0;
        while ((n >> s) >= r - l) ++s;
        for (int i = l; i < r; ++i) ++prefix[l + (data[i].second >> s)];
        prefix[l] += l;
        partial_sum(prefix.begin() + l, prefix.begin() + r, prefix.begin() + l);
        return s;
    }

    int count_bucket(int l, int r, T x) const {
        size_t v = bucket(x);
        int a = start[v], b = start[v + 1];
        if (b - a <= small) {
            int ans = 0;
            for (int i = a; i < b; ++i)
                ans += (data[i].first == x) & (l <= data[i].second) & (data[i].second < r);
            return ans;
        }
        int s = kind[v];
        if (!s) {
            auto begin = data.begin() + a, end = data.begin() + b;
            return lower_bound(begin, end, Entry{x, r}) - lower_bound(begin, end, Entry{x, l});
        }
        if (data[a].first != x) return 0;
        if (s < 0) {
            const auto& d = dense[-s - 1];
            return d.rank(r) - d.rank(l);
        }
        return rank(a, s, r) - rank(a, s, l);
    }

public:
    explicit StaticRangeFrequency(const vector<T>& a) : n(a.size()) {
        if (!n) return;
        auto extremes = minmax_element(a.begin(), a.end());
        lo = *extremes.first;
        hi = *extremes.second;
        if (all_of(a.begin(), a.end(), [&](T x) { return x == lo || x == hi; })) {
            prefix.resize(n + 1);
            for (int i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + (a[i] == lo);
            return;
        }
        size_t buckets = 2;
        while (buckets < a.size()) {
            buckets *= 2;
            --shift;
        }
        start.resize(buckets + 1);
        for (T x : a) ++start[bucket(x)];
        partial_sum(start.begin(), start.end(), start.begin());
        data.resize(n);
        for (int i = n - 1; i >= 0; --i) data[--start[bucket(a[i])]] = {a[i], i};
        kind.resize(buckets);
        for (size_t v = 0; v < buckets; ++v)
            if (start[v + 1] - start[v] > small) kind[v] = build_bucket(start[v], start[v + 1]);
    }

    int freq(int l, int r, T x) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r || x < lo || x > hi) return 0;
        if (data.empty()) {
            int cnt = prefix[r] - prefix[l];
            return x == lo ? cnt : x == hi ? r - l - cnt : 0;
        }
        return count_bucket(l, r, x);
    }
};

#endif

/**
 * @brief 静的区間の頻度クエリ
 */
