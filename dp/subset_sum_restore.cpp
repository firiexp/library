#ifndef FIRIEXP_LIBRARY_DP_SUBSET_SUM_RESTORE_CPP
#define FIRIEXP_LIBRARY_DP_SUBSET_SUM_RESTORE_CPP

inline optional<vector<int>> subset_sum_restore(const vector<int>& weights, int target) {
    if (!target) return vector<int>{};
    int last = target / 64, limit = 0;
    vector<unsigned long long> reachable(last + 1);
    vector<int> item(size_t(target) + 1, -1);
    reachable[0] = 1;
    for (int i = 0; i < (int)weights.size(); ++i) {
        int w = weights[i];
        if (w == 0 || w > target) continue;
        int block = w / 64, shift = w % 64;
        limit += min(w, target - limit);
        for (int j = limit / 64; j >= block; --j) {
            auto added = reachable[j - block] << shift;
            if (shift && j > block) added |= reachable[j - block - 1] >> (64 - shift);
            added &= ~reachable[j];
            reachable[j] |= added;
            while (added) {
                int sum = j * 64 + __builtin_ctzll(added);
                if (sum > target) break;
                item[sum] = i;
                added &= added - 1;
            }
        }
        if (item[target] != -1) break;
    }
    if (item[target] == -1) return nullopt;
    vector<int> indices;
    while (target) {
        int i = item[target];
        indices.push_back(i);
        target -= weights[i];
    }
    reverse(indices.begin(), indices.end());
    return indices;
}

#endif

/**
 * @brief 部分和を作る添字列の復元
 */
