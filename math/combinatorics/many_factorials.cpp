#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_MANY_FACTORIALS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_MANY_FACTORIALS_CPP

#include "../../fps/evaluation/sample_point_shift.cpp"

namespace many_factorials_detail {
inline constexpr int max_bits = clamp(NTT::max_base - 3, 1, 14);
inline constexpr int max_blocks = ntt_mod >> min(10, max_bits + 1);
inline vector<mint> cache[max_bits + 1];

inline bool follows(const vector<long long> &ns, int i) {
    return i && (ns[i] == ns[i - 1] || ns[i] - 1 == ns[i - 1]);
}

inline int select_bits(const vector<long long> &ns, int max_n) {
    long long best = 1LL << 60;
    int result = 0;
    if (max_n <= 2000000)
        best = 3LL * max(0, max_n + 1 - int(cache[0].size()));
    for (int b = 6; b <= max_bits; ++b) {
        int w = 1 << b, count = (max_n + w / 2) >> b;
        if (count > max_blocks) continue;
        int extra = count + 1 - int(cache[b].size());
        long long cost = extra > 0 ? 14LL * extra + 64 * w : 0;
        if (cost >= best) continue;
        for (int i = 0; i < int(ns.size()); ++i) {
            if (ns[i] >= ntt_mod || follows(ns, i)) continue;
            int r = int(ns[i]) & (w - 1);
            cost += min(r, w - r);
            if (cost >= best) break;
        }
        if (cost < best) best = cost, result = b;
    }
    return result;
}

inline const vector<mint> &blocks(int bits, int n) {
    auto &table = cache[bits];
    if (table.empty()) table.push_back(1);
    int start = int(table.size()) - 1, width = 1 << bits;
    if (n <= start) return table;
    if (!bits) {
        table.resize(n + 1);
        for (int i = start + 1; i <= n; ++i) table[i] = table[i - 1] * mint::raw(i);
        return table;
    }
    n = min({max_blocks, ntt_mod / (2 * width), max(n, 2 * start)});
    vector<mint> f{1};
    f.reserve(width);
    for (int w = 1; w < width; w *= 2) {
        auto g = sample_point_shift(f, mint(w), 3 * w);
        auto get = [&](int i) { return i < w ? f[i] : g[i - w]; };
        f.resize(2 * w);
        for (int j = 0; j < 2 * w; ++j)
            f[j] = get(2 * j) * get(2 * j + 1) * mint((2 * j + 1) * w);
    }
    auto values = sample_point_shift(f, mint(start), n - start);
    table.resize(n + 1);
    for (int i = start; i < n; ++i)
        table[i + 1] = table[i] * (values[i - start] * mint::raw((i + 1) * width));
    return table;
}

inline mint product(int l, int r) {
    mint a = 1, b = 1, c = 1, d = 1;
    for (; l + 4 <= r; l += 4) {
        a *= mint::raw(l + 1);
        b *= mint::raw(l + 2);
        c *= mint::raw(l + 3);
        d *= mint::raw(l + 4);
    }
    for (; l < r; ++l) a *= mint::raw(l + 1);
    return (a * b) * (c * d);
}
}

inline vector<mint> many_factorials(const vector<long long> &ns) {
    using namespace many_factorials_detail;
    assert(ns.size() <= size_t(numeric_limits<int>::max()));
    int q = ns.size(), max_n = -1;
    bool upper = false;
    vector<mint> ans(q);
    for (auto n : ns) {
        assert(n >= 0);
        if (n >= ntt_mod) continue;
        upper |= n > ntt_mod / 2;
        max_n = max(max_n, min(int(n), ntt_mod - 1 - int(n)));
    }
    if (max_n < 0) return ans;
    int bits = select_bits(ns, max_n);
    int width = 1 << bits;
    auto index = [&](int n) { return (n + width / 2) >> bits; };
    const auto &table = blocks(bits, index(max_n));
    if (!bits && !upper) {
        for (int i = 0; i < q; ++i) if (ns[i] < ntt_mod) ans[i] = table[ns[i]];
        return ans;
    }
    vector<mint> den(q);
    mint total = 1;
    struct Item { int key; mint a, b; } memo[1021]{};
    for (int i = 0; i < q; ++i) {
        if (ns[i] >= ntt_mod || follows(ns, i)) continue;
        int n = ns[i];
        auto &[key, a, b] = memo[n % 1021];
        if (key != n + 1) {
            key = n + 1;
            int m = min(n, ntt_mod - 1 - n), k = index(m), x = k * width;
            a = table[k];
            b = 1;
            if (m > x) a *= product(x, m);
            if (m < x) b = product(m, x);
            if (n != m) {
                swap(a, b);
                if (!(n & 1)) a = -a;
            }
        }
        if (b == mint(1)) ans[i] = a;
        else {
            den[i] = b;
            ans[i] = a * total;
            total *= b;
        }
    }
    mint inv = total.inv();
    for (int i = q - 1; i >= 0; --i) {
        if (den[i] == mint(0)) continue;
        ans[i] *= inv;
        inv *= den[i];
    }
    for (int i = 1; i < q; ++i) {
        if (ns[i] >= ntt_mod || ans[i] != mint(0)) continue;
        ans[i] = ns[i] == ns[i - 1] ? ans[i - 1] : ans[i - 1] * mint::raw(ns[i]);
    }
    return ans;
}

#endif

/**
 * @brief Many Factorials
 */
