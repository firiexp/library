#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_FREQUENCY_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_FREQUENCY_CPP

template<class T>
class StaticRangeFrequency {
    static_assert(is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8);
    using U = unsigned long long;
    using Entry = pair<conditional_t<(sizeof(T) < 4), int, T>, int>;
    static constexpr int small = 12;
    static constexpr int run = -65;

    static int popcount(U x) {
        x -= (x >> 1) & 0x5555555555555555ULL;
        x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
        return (((x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL) * 0x0101010101010101ULL) >> 56;
    }

    struct Dense {
        vector<U> bits;
        vector<int> prefix;

        int rank(int x) const {
            U mask = (1ULL << (x & 63)) - 1;
            return prefix[x >> 6] + popcount(bits[x >> 6] & mask);
        }
    };

    int n, shift = 63;
    T first{}, second{};
    U multiplier = (chrono::steady_clock::now().time_since_epoch().count() * 0x9e3779b97f4a7c15ULL) | 1;
    vector<int> start, positions;
    vector<signed char> kind;
    vector<Entry> data;
    vector<Dense> dense;

    size_t bucket(T x) const {
        return ((U)x * multiplier) >> shift;
    }

    int rank(int base, int s, int x) const {
        const auto &z = data[base + 1 + (x >> s)];
        unsigned p = z.first;
        int l = z.second;
        if (p < (1U << 30)) {
            unsigned d = x & ((1U << s) - 1);
            if (s > 10) return l + int((p & 32767) < d) + int((p >> 15) < d);
            return l + int((p & 1023) < d) + int(((p >> 10) & 1023) < d) + int((p >> 20) < d);
        }
        int r = l + (p & 0x3fffffff);
        if (r - l > small)
            return lower_bound(positions.begin() + l, positions.begin() + r, x) - positions.begin();
        while (l < r && positions[l] < x) ++l;
        return l;
    }

    int build_bucket(int l, int r) {
        for (int i = l + 1; i < r; ++i) {
            if (data[i].first == data[l].first) continue;
            sort(data.begin() + l, data.begin() + r);
            return 0;
        }
        if (data[r - 1].second - data[l].second == r - l - 1) return run;
        if (r - l >= (n - 1) / 64 + 1) {
            auto& d = dense.emplace_back();
            d.bits.resize(n / 64 + 1);
            d.prefix.resize(d.bits.size());
            for (int i = l; i < r; ++i) {
                int p = data[i].second;
                d.bits[p >> 6] |= 1ULL << (p & 63);
            }
            for (int b = 1; b < (int)d.bits.size(); ++b)
                d.prefix[b] = d.prefix[b - 1] + popcount(d.bits[b - 1]);
            return -(int)dense.size();
        }
        if (r - l < 24) return 0;
        if (positions.empty()) positions.resize(n);
        int s = 0;
        while ((n >> s) >= r - l - 1) ++s;
        int last = n >> s;
        for (int i = l; i < r; ++i) positions[i] = data[i].second;
        Entry *part = data.data() + l + 1;
        fill_n(part, last + 1, Entry{0x3fffffff, 0});
        if (s <= 15) {
            int width = s <= 10 ? 10 : 15;
            unsigned mask = (1u << s) - 1;
            for (int i = l; i < r; ++i) {
                int pos = positions[i];
                auto &z = part[pos >> s];
                ++z.second;
                z.first = (z.first >> width) | ((pos & mask) << (30 - width));
            }
        } else {
            for (int i = l; i < r; ++i) ++part[positions[i] >> s].second;
        }
        for (int i = 0, sum = l; i <= last; ++i) {
            auto &z = part[i];
            int c = z.second;
            if (s > 15 || c > (s <= 10 ? 3 : 2)) z.first = (1 << 30) + c;
            z.second = sum;
            sum += c;
        }
        return s;
    }

    int count_bucket(int l, int r, T x) const {
        size_t v = bucket(x);
        int a = start[v], b = start[v + 1];
        if (b - a <= small) {
            int ans = 0;
            constexpr int width = sizeof(T) > 4 ? 1 : 4;
            const auto *items = data.data() + a;
            for (int i = 0; i < width; ++i) {
                const auto &e = items[i];
                ans += int(i < b - a) & int(e.first == x) & int(unsigned(e.second - l) < unsigned(r - l));
            }
            for (int i = width; i < b - a; ++i)
                ans += int(items[i].first == x) & int(unsigned(items[i].second - l) < unsigned(r - l));
            return ans;
        }
        int s = kind[v];
        if (!s) {
            auto begin = data.begin() + a, end = data.begin() + b;
            return lower_bound(begin, end, Entry{x, r}) - lower_bound(begin, end, Entry{x, l});
        }
        if (data[a].first != x) return 0;
        if (s == run) {
            int start = data[a].second;
            return max(0, min(r, start + (b - a)) - max(l, start));
        }
        if (s < 0) {
            const auto& d = dense[-s - 1];
            return d.rank(r) - d.rank(l);
        }
        return rank(a, s, r) - rank(a, s, l);
    }

public:
    explicit StaticRangeFrequency(const vector<T>& a) : n(a.size()) {
        if (!n) return;
        first = second = a[0];
        for (T x : a) if (x != first) {
            second = x;
            break;
        }
        if (first == second) return;
        if (all_of(a.begin(), a.end(), [&](T x) { return x == first || x == second; })) {
            positions.resize(n + 1);
            for (int i = 0; i < n; ++i) positions[i + 1] = positions[i] + (a[i] == first);
            return;
        }
        size_t buckets = 2;
        while (buckets < a.size()) {
            buckets *= 2;
            --shift;
        }
        if (n >= 16384) {
            bool seen[2048]{};
            int hits = 0;
            for (int j = 0; j < 4096; ++j) {
                int i = (U((0x9e3779b9U * j) & 0xffffffffU) * n) >> 32;
                int h = bucket(a[i]) & 2047;
                hits += seen[h];
                seen[h] = true;
            }
            if (hits >= 3000) {
                buckets >>= 4;
                shift += 4;
            }
        }
        start.resize(buckets + 1);
        for (T x : a) ++start[bucket(x)];
        partial_sum(start.begin(), start.end(), start.begin());
        data.resize(size_t(n) + small);
        for (int i = n - 1; i >= 0; --i) data[--start[bucket(a[i])]] = {a[i], i};
        kind.resize(buckets);
        for (size_t v = 0; v < buckets; ++v)
            if (start[v + 1] - start[v] > small) kind[v] = build_bucket(start[v], start[v + 1]);
    }

    int freq(int l, int r, T x) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return 0;
        if (data.empty()) {
            if (first == second) return x == first ? r - l : 0;
            int cnt = positions[r] - positions[l];
            return (x == first) * cnt + (x == second) * (r - l - cnt);
        }
        return count_bucket(l, r, x);
    }
};

#endif

/**
 * @brief 静的区間の頻度クエリ
 */
