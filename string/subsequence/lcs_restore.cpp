#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_LCS_RESTORE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_LCS_RESTORE_CPP

#include "lcs_bit.cpp"

inline vector<pair<int, int>> lcs_restore(const string &a, const string &b) {
    if (a.empty() || b.empty()) return {};
    bool swapped = a.size() < b.size();
    const string &x = swapped ? b : a;
    const string &y = swapped ? a : b;
    assert(x.size() <= size_t(numeric_limits<int>::max()));
    int n = x.size(), m = y.size();
    int lead = 0, tail = 0;
    while (lead < m && x[lead] == y[lead]) ++lead;
    while (tail < m - lead && x[n - 1 - tail] == y[m - 1 - tail]) ++tail;

    using Word = lcs_bit_detail::Word;
    lcs_bit_detail::Rows rows;
    vector<Word> prefix;
    vector<pair<int, Word>> changes;
    vector<pair<int, int>> result;
    if (lead + tail == m) result.reserve(m);
    auto emit = [&](int i, int j) {
        if (swapped) result.emplace_back(j, i);
        else result.emplace_back(i, j);
    };
    auto solve_word = [&](int left, int right, int lo, int hi) {
        assert(1 <= hi - lo && hi - lo <= 64);
        Word matches[256]{};
        for (int j = lo; j < hi; ++j) matches[(unsigned char)y[j]] |= 1ULL << (hi - 1 - j);
        changes.clear();
        Word d = 0;
        Word full = ~0ULL >> (64 - (hi - lo));
        for (int i = right - 1; i >= left && d != full; --i) {
            Word before = d;
            lcs_bit_detail::update_scalar(&d, &matches[(unsigned char)x[i]], 1);
            if (d != before) changes.emplace_back(i, before);
        }
        int length = __builtin_popcountll(d);
        Word active = full;
        for (auto it = changes.rbegin(); it != changes.rend() && length; ++it) {
            auto [i, skip] = *it;
            Word candidates = matches[(unsigned char)x[i]] & active;
            if (!candidates || __builtin_popcountll(skip & active) == length) continue;
            int bit = 63 - __builtin_clzll(candidates);
            emit(i, hi - 1 - bit);
            active = (1ULL << bit) - 1;
            --length;
        }
    };
    auto solve = [&](auto &&self, int left, int right, int lo, int hi) -> void {
        if (left == right || lo == hi) return;
        if (right - left == 1) {
            for (int j = lo; j < hi; ++j) if (x[left] == y[j]) {
                emit(left, j);
                break;
            }
            return;
        }
        int width = hi - lo;
        if (width <= 64) {
            solve_word(left, right, lo, hi);
            return;
        }
        int mid = left + (right - left) / 2;
        rows.compute(x.begin() + left, x.begin() + mid, y.begin() + lo, width);
        rows.dp.swap(prefix);
        rows.compute(x.rend() - right, x.rend() - mid, y.rend() - hi, width);
        int split = 0, delta = 0, best = 0;
        for (int j = 0; j < width; ++j) {
            int k = width - 1 - j;
            delta += int((prefix[j / 64] >> (j % 64)) & 1);
            delta -= int((rows.dp[k / 64] >> (k % 64)) & 1);
            if (delta > best) {
                best = delta;
                split = j + 1;
            }
        }
        if (!best && none_of(rows.dp.begin(), rows.dp.end(), [](Word x) { return x; })) return;
        self(self, left, mid, lo, lo + split);
        self(self, mid, right, lo + split, hi);
    };

    for (int i = 0; i < lead; ++i) emit(i, i);
    int j = m - tail;
    for (int i = n - tail; j > lead && i >= j;) {
        --i;
        if (x[i] == y[j - 1]) emit(i, --j);
    }
    if (j == lead) {
        reverse(result.begin() + lead, result.end());
    } else {
        result.erase(result.begin() + lead, result.end());
        solve(solve, lead, n - tail, lead, m - tail);
    }
    for (int i = tail; i > 0; --i) emit(n - i, m - i);
    return result;
}

#endif

/**
 * @brief 最長共通部分列の添字復元
 */
