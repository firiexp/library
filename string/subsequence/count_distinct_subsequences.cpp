#ifndef FIRIEXP_LIBRARY_STRING_COUNT_DISTINCT_SUBSEQUENCES_CPP
#define FIRIEXP_LIBRARY_STRING_COUNT_DISTINCT_SUBSEQUENCES_CPP

#include "../../datastructure/container/hash_map.cpp"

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
    if constexpr (std::is_integral_v<T>) {
        HashMap<T, int> id;
        id.reserve(a.size());
        vector<Count> last;
        Count total(1);
        for (T x : a) {
            int& slot = id[x];
            if (slot == 0) {
                slot = (int)last.size() + 1;
                last.push_back(total);
                total = total + total;
            } else {
                Count& previous = last[slot - 1];
                Count next = total + total - previous;
                previous = total;
                total = next;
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
