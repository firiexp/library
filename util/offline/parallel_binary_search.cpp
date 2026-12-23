#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_PARALLEL_BINARY_SEARCH_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_PARALLEL_BINARY_SEARCH_CPP

template<class Reset, class Apply, class Check>
vector<int> parallel_binary_search(int m, int q, Reset reset, Apply apply, Check check) {
    assert(0 <= m && m < numeric_limits<int>::max() && q >= 0);
    if (q == 0) return {};
    vector<int> order(q), lower(q), upper(q, m + 1);
    iota(order.begin(), order.end(), 0);
    bool active = true;
    while (active) {
        reset();
        active = false;
        int applied = 0;
        for (int i = 0, j; i < q; i = j) {
            int left = lower[i], right = upper[i];
            j = i + 1;
            while (j < q && lower[j] == left && upper[j] == right) ++j;
            if (left == right) continue;
            int mid = left + (right - left - 1) / 2;
            while (applied < mid) apply(applied++);
            int split = partition(order.begin() + i, order.begin() + j,
                                  [&](int id) { return check(id); }) - order.begin();
            fill(upper.begin() + i, upper.begin() + split, mid);
            fill(lower.begin() + split, lower.begin() + j, mid + 1);
            active |= (i < split && left < mid) || (split < j && mid + 1 < right);
        }
    }
    auto answer = std::move(upper);
    for (int i = 0; i < q; ++i) answer[order[i]] = lower[i];
    return answer;
}

#endif

/**
 * @brief 並列二分探索
 */
