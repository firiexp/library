#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_SUBSET_SUM_COUNTS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_SUBSET_SUM_COUNTS_CPP

#include "../../fps/core/ntt.cpp"

namespace subset_sum_counts_detail {
inline constexpr int small = 5;
inline constexpr size_t sparse = 128;

inline vector<mint> small_weights(vector<mint> counts, int last) {
    constexpr int capacity = small * (small + 1) / 2 + 1;
    mint denominator[capacity]{}, numerator[capacity]{};
    denominator[0] = 1;
    int order = 0;
    for (int i = 1; i <= last; ++i) if (counts[i] != mint(0)) {
        mint coefficient = mint(i) * counts[i];
        order += i;
        for (int j = order; j >= i; --j) {
            numerator[j] += numerator[j - i] + coefficient * denominator[j - i];
            denominator[j] += denominator[j - i];
        }
    }
    static_assert((capacity - 1ULL) * (ntt_mod - 1)
                  <= numeric_limits<unsigned long long>::max() / (ntt_mod - 1));
    for (int i = 1; i <= order; ++i) numerator[i] += mint(i) * denominator[i];
    vector<mint> result = std::move(counts);
    int n = result.size() - 1;
    if (n >= 1) result[1] = 1;
    for (int i = 2; i <= n; ++i) result[i] = mint(ntt_mod - ntt_mod / i) * result[ntt_mod % i];
    result[0] = 1;
    for (int i = 1; i <= n; ++i) {
        unsigned long long left = 0, right = 0;
        for (int j = 1; j <= min(order, i); ++j) {
            unsigned long long value = result[i - j].val;
            left += numerator[j].val * value;
            right += denominator[j].val * value;
        }
        result[i] = result[i] * mint::raw(left % ntt_mod) - mint::raw(right % ntt_mod);
    }
    return result;
}

inline vector<mint> coefficients(const vector<int>& weights, int n, int step, size_t num) {
    int upper = n * step;
    if (num <= sparse) {
        vector<mint> dp(n + 1);
        dp[0] = 1;
        int last = 0;
        for (int weight : weights) if (weight && weight <= upper) {
            int w = weight / step;
            last = min(n, last + w);
            for (int i = last; i >= w; --i) dp[i] += dp[i - w];
        }
        return dp;
    }
    poly freq(n + 1);
    if (step == 1 && weights.size() < size_t(ntt_mod)) {
        for (int w : weights) if (w && w <= n) ++freq[w].val;
    } else if (step == 1) {
        for (int w : weights) if (w && w <= n) ++freq[w];
    } else {
        for (int w : weights) if (w && w <= upper) ++freq[w / step];
    }
    int first = 1;
    while (first <= n && freq[first] == mint(0)) ++first;
    if (first > n / 2) {
        freq[0] = 1;
        return std::move(freq.v);
    }
    int last = n;
    while (last > first && freq[last] == mint(0)) --last;
    if (last <= small) return small_weights(std::move(freq.v), last);
    for (int i = last; i >= first; --i) {
        if (freq[i] == mint(0)) continue;
        mint coefficient = freq[i] * mint(i);
        freq[i] = coefficient;
        for (int j = i + i; j <= n; j += i) {
            coefficient = -coefficient;
            freq[j] += coefficient;
        }
    }
    freq.v.erase(freq.v.begin());
    freq = freq.integral();
    return freq.exp().v;
}
}

inline vector<mint> subset_sum_counts(const vector<int>& weights, int max_sum) {
    assert(0 <= max_sum && max_sum < ntt_mod);
    int step = 0;
    size_t num = 0;
    long long total = 0, zeros = 0;
    assert(all_of(weights.begin(), weights.end(), [](int w) { return w >= 0; }));
    for (auto it = weights.begin(); it != weights.end(); ++it) {
        int w = *it;
        if (w == 0) ++zeros;
        else if (w <= max_sum) {
            if (step != 1 && (step == 0 || w % step != 0)) step = gcd(step, w);
            if (total <= 2LL * max_sum) total += w;
            ++num;
            if (step == 1 && total >= 2LL * max_sum && num > subset_sum_counts_detail::sparse) {
                zeros += count(next(it), weights.end(), 0);
                break;
            }
        }
    }
    mint factor = mint(2).pow(zeros);
    if (num == 0) {
        vector<mint> result(max_sum + 1);
        result[0] = factor;
        return result;
    }
    int n = min<long long>(max_sum / step, total / step / 2);
    auto result = subset_sum_counts_detail::coefficients(weights, n, step, num);
    if (factor != mint(1)) for (auto& x : result) x *= factor;
    if (n == max_sum) return result;
    vector<mint> full(max_sum + 1);
    for (int i = 0; i <= n; ++i) {
        full[i * step] = result[i];
        long long mirror = total - i * step;
        if (mirror <= max_sum) full[mirror] = result[i];
    }
    return full;
}

#endif

/**
 * @brief 和ごとの部分集合数
 */
