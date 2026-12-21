#ifndef FIRIEXP_LIBRARY_DP_SUBSET_SUM_RESTORE_CPP
#define FIRIEXP_LIBRARY_DP_SUBSET_SUM_RESTORE_CPP

inline optional<vector<int>> subset_sum_restore(const vector<int>& weights, int target) {
    if (!target) return vector<int>{};
    long long total = 0;
    for (int w : weights) {
        if (w <= target) total += w;
        if (total >= target) break;
    }
    if (total < target) return nullopt;

    using Word = unsigned long long;
    auto lowest = [](Word x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctzll(x);
#else
        int i = 0;
        for (; !(x & 1); x >>= 1) ++i;
        return i;
#endif
    };
    int words = target / 64 + 1, pairs = (target / 2) / 64 + 1;
    vector<Word> storage(1 + 2 * words + pairs);
    Word *bits = storage.data() + 1, *seen = bits + words, *pending = seen + words;
    bits[0] = 1;
    unique_ptr<int[]> trace(new int[64ULL * words]);
    int limit = 0, first = 0, smallest = target;
    auto add = [&, bits, trace = trace.get()](int w) {
        int low = max(first, int((unsigned(w) + smallest) / 64));
        smallest = min(smallest, w);
        int rest = target - w;
        if ((bits[rest / 64] >> (rest % 64)) & 1) {
            trace[target] = w;
            return true;
        }
        int block = w / 64, shift = w % 64;
        limit += min(w, target - limit);
        Word carry = bits[limit / 64 - block] << shift;
        for (int j = limit / 64; j >= low; --j) {
            Word prev = bits[j - block - 1];
            Word added = carry | ((prev >> 1) >> (63 - shift));
            carry = prev << shift;
            added &= ~bits[j];
            if (!added) continue;
            bits[j] |= added;
            while (added) {
                trace[j * 64 + lowest(added)] = w;
                added &= added - 1;
            }
        }
        auto bit = 1ULL << shift;
        if (!(bits[block] & bit)) {
            trace[w] = w;
            bits[block] |= bit;
        }
        while (first < words && bits[first] == ~Word(0)) ++first;
        return false;
    };

    int n = 0;
    bool found = false;
    long long sum = 0;
    while (n < (int)weights.size() && !found) {
        long long end = sum ? 2 * sum : target;
        while (!found && sum < end && n < (int)weights.size()) {
            int w = weights[n++];
            if (!w || w > target) continue;
            sum += w;
            for (;; w += w) {
                int j = w / 64;
                auto mask = 1ULL << (w % 64);
                if (!(seen[j] & mask)) {
                    seen[j] |= mask;
                    found = add(w);
                    break;
                }
                if (w > target / 2) break;
                pending[j] ^= mask;
                if (pending[j] & mask) break;
            }
        }
        for (int j = 0; !found && j < pairs; ++j) {
            auto x = pending[j];
            pending[j] = 0;
            while (!found && x) {
                found = add(j * 64 + lowest(x));
                x &= x - 1;
            }
        }
    }
    if (!found) return nullopt;

    vector<int> indices;
    indices.reserve(min(n, target / smallest));
    for (int s = target; s; s -= trace[s]) indices.push_back(trace[s]);
    int *unused = trace.get();
    for (int j = 0; j < words; ++j)
        for (auto x = seen[j]; x; x &= x - 1) unused[j * 64 + lowest(x)] = 0;
    for (int i = 0; i < n; ++i) {
        int w = weights[i];
        if (w && w <= target) ++unused[w];
    }
    while (!indices.empty()) {
        int w = indices.back();
        indices.pop_back();
        if (unused[w]) --unused[w];
        else {
            indices.push_back(w / 2);
            indices.push_back(w / 2);
        }
    }
    for (int i = 0; i < n; ++i) {
        int w = weights[i];
        if (w && w <= target && --unused[w] < 0) indices.push_back(i);
    }
    return indices;
}

#endif

/**
 * @brief 部分和を作る添字列の復元
 */
