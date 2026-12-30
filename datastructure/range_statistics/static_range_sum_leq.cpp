#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_SUM_LEQ_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_SUM_LEQ_CPP

namespace static_range_sum_leq_detail {
using Key = uint64_t;

template<class T, class V>
struct Order {
    struct Entry {
        V value;
        int index;
    };

    T low, high;
    int shift = 0, cap = 0;
    Key off = 0;
    vector<Entry> sorted;
    vector<int> start;

    int digit(T value) const {
        Key x = Key(value) - Key(low);
        if (!cap) return int(x >> shift);
        return x < off ? 0 : 1 + int(min(Key(cap - 1), (x - off) >> shift));
    }

    Order(const vector<T> &a, T low, T high) : low(low), high(high), sorted(a.size()) {
        Key span = Key(high) - Key(low);
        Key l = span, r = 0;
        for (size_t i = 0; i < a.size(); i += (a.size() + 31) / 32) {
            Key x = Key(a[i]) - Key(low);
            l = min(l, x);
            r = max(r, x);
        }
        if (r - l < span / 16) {
            Key pad = (r - l) / 8;
            off = l - min(l, pad);
            Key end = r + min(span - r, pad);
            while (((end - off) >> shift) >= a.size() - 2) ++shift;
            cap = int((end - off) >> shift) + 2;
        } else {
            while ((span >> shift) >= a.size()) ++shift;
        }
        int groups = cap ? cap + 1 : digit(high) + 1;
        start.resize(groups + 1);
        for (T x : a) ++start[digit(x)];
        for (int i = 0; i < groups; ++i) start[i + 1] += start[i];
        for (int i = 0; i < int(a.size()); ++i) {
            sorted[--start[digit(a[i])]] = {V(Key(a[i]) - Key(low)), i};
        }
        if (!shift && !cap) return;
        for (int i = 0; i < groups; ++i) {
            int l = start[i], r = start[i + 1];
            if (r - l > 1) sort(sorted.begin() + l, sorted.begin() + r, [](const Entry &a, const Entry &b) {
                return a.value < b.value;
            });
        }
    }

    int upper(T value) const {
        if (value < low) return 0;
        if (value >= high) return int(sorted.size());
        int b = digit(value);
        V target = V(Key(value) - Key(low));
        int l = start[b], r = start[b + 1];
        if (!shift && (!cap || (b && b != cap))) return r;
        if (r == l + 1) return l + (sorted[l].value <= target);
        if (r - l < 8) {
            while (l < r && sorted[l].value <= target) ++l;
            return l;
        }
        return int(upper_bound(sorted.begin() + l, sorted.begin() + r, target,
                              [](V v, const Entry &e) { return v < e.value; }) - sorted.begin());
    }
};

template<class Sum>
struct Sweep {
    struct Node {
        int count = 0;
        Sum sum{};
    };
    vector<Node> bit;

    explicit Sweep(int n) : bit(size_t(n) + 1) {}

    void insert(int i, Sum w) {
        for (unsigned x = i + 1; x < bit.size(); x += x & -x) {
            ++bit[x].count;
            bit[x].sum += w;
        }
    }

    Node prefix(int i) const {
        Node result;
        for (; i; i &= i - 1) {
            result.count += bit[i].count;
            result.sum += bit[i].sum;
        }
        return result;
    }
};

struct Packed {
    static constexpr int shift = 16;
    static constexpr int block = 1 << shift;
    static constexpr Key unit = Key(1) << 48;
    Key base;
    vector<Key> bit;
    Sweep<Key> top;

    Packed(int n, Key base) : base(base), bit(size_t(n) + 1), top(n >> shift) {}

    void insert(int i, Key w) {
        Key inc = unit + (w - base);
        int b = i >> shift;
        unsigned end = min(unsigned(bit.size()), unsigned(b + 1) << shift);
        for (unsigned x = i + 1; x < end; x += x & -x) bit[x] += inc;
        top.insert(b, w);
    }

    auto prefix(int i) const {
        auto out = top.prefix(i >> shift);
        Key v = 0;
        const Key *p = bit.data() + (i & ~(block - 1));
        int k = i & (block - 1);
        do {
            v += p[k];
            k &= k - 1;
            v += p[k];
            k &= k - 1;
            v += p[k];
            k &= k - 1;
            v += p[k];
            k &= k - 1;
        } while (k);
        int count = int(v >> 48);
        out.count += count;
        out.sum += (v & (unit - 1)) + base * count;
        return out;
    }
};

template<class Sum, class T, class V, class Next, class Emit>
inline void sweep(const vector<T> &a, const Order<T, V> &order, int q, Next &next, Emit &emit) {
    int n = int(a.size());
    struct Query {
        int l = 0, r = 0;
        Sum sum{};
    };
    for (int remaining = q; remaining > 0;) {
        int batch = int(min<long long>(remaining, 4LL * n));
        remaining -= batch;
        vector<Query> queries(batch);
        vector<int> head(n + 1, -1), link(batch);
        int last = 0, ranks[32];
        for (int i = 0; i < batch; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            int k = l < r ? order.upper(x) : 0;
            if (k) queries[i] = {l, r, Sum()};
            ranks[i % 32] = k;
#if defined(__GNUC__) || defined(__clang__)
            __builtin_prefetch(&head[k], 1);
#endif
            if (k < n) last = max(last, k);
            if (i % 32 == 31 || i + 1 == batch) {
                for (int j = i & ~31; j <= i; ++j) {
                    int d = ranks[j % 32];
                    link[j] = head[d];
                    head[d] = j;
                }
            }
        }
        if (head[n] != -1) {
            if (last >= n / 2) last = n;
            else {
                vector<Sum> total(n + 1);
                for (int j = 0; j < n; ++j) total[j + 1] = total[j] + Sum(a[j]);
                for (int i = head[n]; i >= 0; i = link[i]) {
                    auto &v = queries[i];
                    v.sum = total[v.r] - total[v.l];
                    v.l = v.r - v.l;
                }
            }
        }
        auto solve = [&](auto bit) {
            for (int k = 0; k < last; ++k) {
#if defined(__GNUC__) || defined(__clang__)
                if (last - k > 18) {
                    int h = max(head[k + 19], 0);
                    __builtin_prefetch(&queries[h], 1);
                    __builtin_prefetch(&link[h]);
                    __builtin_prefetch(&bit.bit[order.sorted[k + 18].index], 1);
                }
#endif
                const auto &e = order.sorted[k];
                if constexpr (is_same_v<Sum, Key>) bit.insert(e.index, Key(order.low) + e.value);
                else bit.insert(e.index, Sum(a[e.index]));
                for (int i = head[k + 1]; i >= 0; i = link[i]) {
                    auto &v = queries[i];
                    auto left = bit.prefix(v.l), right = bit.prefix(v.r);
                    v.l = right.count - left.count;
                    v.sum = right.sum - left.sum;
                }
            }
        };
        if (last) {
            if constexpr (is_same_v<Sum, Key> && is_same_v<V, uint32_t>) solve(Packed(n, Key(order.low)));
            else solve(Sweep<Sum>(n));
        }
        for (auto &v : queries) emit(v.l, v.sum);
    }
}

template<class Sum, class T, class Next, class Emit>
inline void run(const vector<T> &a, int q, Next &next, Emit &emit) {
    int n = int(a.size());
    if (q <= 8 || n <= 64) {
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            int count = 0;
            Sum sum{};
            for (int j = l; j < r; ++j) {
                count += a[j] <= x;
                sum += a[j] <= x ? Sum(a[j]) : Sum();
            }
            emit(count, sum);
        }
        return;
    }
    auto bounds = minmax_element(a.begin(), a.end());
    T low = *bounds.first, high = *bounds.second;
    if (low == high) {
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            int count = x < low ? 0 : r - l;
            Sum sum = Sum(low) * count;
            emit(count, sum);
        }
        return;
    }
    Key span = Key(high) - Key(low);
    if (span < 8 && n < (1 << 29)) {
        int m = int(span) + 1;
        vector<Key> pref(n + 1), upper((size_t(n / 32) + 1) * m);
        Key mask[8];
        for (int j = 0; j < m; ++j) mask[j] = ~Key(0) >> (56 - 8 * j);
        auto expand = [&](Key v, int j) {
            v &= mask[j];
            Key c = v * 0x0101010101010101ULL >> 56;
            Key d = v * 0x0001020304050607ULL >> 56;
            return (c << 32) + d;
        };
        Key z = 0;
        for (int i = 0; i < n; ++i) {
            z += Key(1) << (8 * (Key(a[i]) - Key(low)));
            if ((i + 1) % 32 == 0) {
                Key *row = upper.data() + size_t((i + 1) / 32) * m;
                for (int j = 0; j < m; ++j) row[j] = row[j - m] + expand(z, j);
                z = 0;
            }
            pref[i + 1] = z;
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            Key v = 0;
            if (x >= low) {
                int j = int(Key(min<T>(high, x)) - Key(low));
                auto get = [&](int p) {
                    return upper[size_t(p / 32) * m + j] + expand(pref[p], j);
                };
                v = get(r) - get(l);
            }
            int count = int(v >> 32);
            Sum sum = Sum(low) * count + Sum(uint32_t(v));
            emit(count, sum);
        }
        return;
    }
    vector<T> values;
    for (T x : a) {
        if (find(values.begin(), values.end(), x) != values.end()) continue;
        values.push_back(x);
        if (values.size() > 8) break;
    }
    if (values.size() <= 8) {
        sort(values.begin(), values.end());
        int m = int(values.size());
        vector<int> upper((size_t(n / 128) + 1) * m);
        vector<Key> pref(n + 1);
        for (int i = 0; i < n; ++i) {
            int k = 0;
            for (int j = 0; j < m; ++j) k += values[j] < a[i];
            Key z = pref[i] + (Key(1) << (8 * k));
            if ((i + 1) % 128 == 0) {
                int *row = upper.data() + size_t((i + 1) / 128) * m;
                for (int j = 0; j < m; ++j) row[j] = row[j - m] + int(z >> (8 * j) & 255);
            } else pref[i + 1] = z;
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r, x] = next();
            assert(0 <= l && l <= r && r <= n);
            int count = 0;
            Sum sum{};
            for (int j = 0; j < m && values[j] <= x; ++j) {
                auto get = [&](int p) {
                    return upper[size_t(p / 128) * m + j] + int(pref[p] >> (8 * j) & 255);
                };
                int c = get(r) - get(l);
                count += c;
                sum += Sum(values[j]) * c;
            }
            emit(count, sum);
        }
        return;
    }
    if (span <= numeric_limits<uint32_t>::max()) sweep<Sum>(a, Order<T, uint32_t>(a, low, high), q, next, emit);
    else sweep<Sum>(a, Order<T, Key>(a, low, high), q, next, emit);
}
}

template<class Sum = long long, class T, class Next, class Emit>
inline void static_range_sum_leq(const vector<T> &a, int q, Next next, Emit emit) {
    static_assert(is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8);
    assert(q >= 0 && a.size() < size_t(numeric_limits<int>::max()));
    if (!q) return;
    using Key = static_range_sum_leq_detail::Key;
    constexpr bool word = is_integral_v<Sum> && sizeof(Sum) <= sizeof(Key);
    using Value = conditional_t<word, Key, Sum>;
    auto send = [&](int count, Value value) {
        if constexpr (word && is_signed_v<Sum>) {
            Sum sum = value <= Key(numeric_limits<Sum>::max()) ? Sum(value) : Sum(-1 - Sum(~value));
            emit(count, sum);
        } else {
            Sum sum = Sum(value);
            emit(count, sum);
        }
    };
    static_range_sum_leq_detail::run<Value>(a, q, next, send);
}

#endif

/**
 * @brief 上限付き区間和と個数
 */
