#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_COUNT_DISTINCT_SUBSEQUENCES_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_COUNT_DISTINCT_SUBSEQUENCES_CPP

template<class T>
T count_distinct_subsequences(string_view s) {
    vector<T> last(256, T(0));
    T total(1);
    for (unsigned char c : s) {
        T next = total + total - last[c];
        last[c] = total;
        total = next;
    }
    return total - T(1);
}

template<class Count, class T>
Count count_distinct_subsequences(const vector<T>& a) {
    if constexpr (std::is_integral_v<T> && sizeof(T) <= 8) {
        if (a.empty()) return Count(0);
        T lo = a[0], hi = lo;
        for (T x : a) {
            lo = min(lo, x);
            hi = max(hi, x);
        }
        Count total(1);
        auto append = [&](Count& last) {
            Count next = total + total - last;
            last = total;
            total = next;
        };
        uint64_t span = uint64_t(hi) - uint64_t(lo);
        if (span < 2 * a.size()) {
            vector<Count> last(span + 1, Count(0));
            for (T x : a) append(last[uint64_t(x) - uint64_t(lo)]);
        } else {
            size_t capacity = 1;
            while (capacity < 2 * a.size()) capacity *= 2;
            vector<int> table(capacity, -1);
            vector<Count> last(a.size(), Count(0));
            uint64_t seed = chrono::steady_clock::now().time_since_epoch().count();
            for (int j = 0; j < (int)a.size(); ++j) {
                T x = a[j];
                uint64_t z = uint64_t(x) + seed;
                z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
                z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
                size_t i = (z ^ (z >> 31)) & (capacity - 1);
                while (table[i] != -1 && a[table[i]] != x) i = (i + 1) & (capacity - 1);
                if (table[i] == -1) table[i] = j;
                append(last[table[i]]);
            }
        }
        return total - Count(1);
    } else {
        vector<T> xs = a;
        sort(xs.begin(), xs.end());
        xs.erase(unique(xs.begin(), xs.end()), xs.end());
        vector<Count> last(xs.size(), Count(0));
        Count total(1);
        for (const T& x : a) {
            size_t idx = lower_bound(xs.begin(), xs.end(), x) - xs.begin();
            Count& previous = last[idx];
            Count next = total + total - previous;
            previous = total;
            total = next;
        }
        return total - Count(1);
    }
}

#endif

/**
 * @brief 相異なる部分列の個数
 */
