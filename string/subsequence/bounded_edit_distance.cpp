#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_BOUNDED_EDIT_DISTANCE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_BOUNDED_EDIT_DISTANCE_CPP

inline int bounded_edit_distance(std::string_view a, std::string_view b, int k) {
    assert(k >= 0);
    if (a.size() > b.size()) std::swap(a, b);
    const size_t n = a.size(), m = b.size(), limit = k;
    if (m - n > limit) return -1;
    const size_t width = std::min(m, 2 * limit) + 1;
    std::vector<size_t> prev(width), curr(width);
    size_t left = 0, right = std::min(m, limit);
    for (size_t j = 0; j <= right; ++j) prev[j] = j;
    for (size_t i = 1; i <= n; ++i) {
        size_t lo = i > limit ? i - limit : 0;
        size_t hi = i + std::min(limit, m - i);
        if (lo == 0) curr[0] = i;
        for (size_t j = std::max<size_t>(1, lo); j <= hi; ++j) {
            size_t cost = prev[j - 1 - left] + (a[i - 1] != b[j - 1]);
            if (j <= right) cost = std::min(cost, prev[j - left] + 1);
            if (j > lo) cost = std::min(cost, curr[j - 1 - lo] + 1);
            curr[j - lo] = cost;
        }
        prev.swap(curr);
        left = lo;
        right = hi;
    }
    return prev[m - left] <= limit ? int(prev[m - left]) : -1;
}

#endif

/**
 * @brief 回数上限付き編集距離
 */
