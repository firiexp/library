#ifndef FIRIEXP_LIBRARY_DP_LIS_CPP
#define FIRIEXP_LIBRARY_DP_LIS_CPP

#include "../datastructure/segmenttree/binaryindexedtree.cpp"

template<class T>
int lis_length(const vector<T>& a, bool strict = true) {
    vector<T> tails;
    for (const T& value : a) {
        auto it = strict ? lower_bound(tails.begin(), tails.end(), value)
                         : upper_bound(tails.begin(), tails.end(), value);
        if (it == tails.end()) tails.push_back(value);
        else *it = value;
    }
    return (int)tails.size();
}

namespace lis_detail {
    template<class T>
    int ranks(const vector<T>& a, bool strict, vector<int>& rank) {
        constexpr bool direct = is_arithmetic_v<T> && !is_same_v<T, bool>;
        using Key = conditional_t<direct, T, int>;
        vector<Key> tails;
        auto run = [&](auto before) {
            int n = a.size(), last = 0, delta = 0;
            for (int i = 0; i < n; ++i) {
                auto less = [&](int k) {
                    if constexpr (direct) return before(tails[k], a[i]);
                    else return before(a[tails[k]], a[i]);
                };
                Key key;
                if constexpr (direct) key = a[i];
                else key = i;
                int size = tails.size();
                int pos = 0;
                if constexpr (!direct) {
                    int right = size;
                    while (pos < right) {
                        int mid = pos + (right - pos) / 2;
                        if (less(mid)) pos = mid + 1;
                        else right = mid;
                    }
                    if (pos == size) tails.push_back(key);
                    else tails[pos] = key;
                } else if (size && !less(0)) {
                    tails[0] = key;
                } else if (size == 0 || less(size - 1)) {
                    tails.push_back(key);
                    pos = size;
                } else {
                    unsigned predicted = unsigned(last) + (delta < 0 ? size + delta : delta);
                    if (predicted >= tails.size()) predicted -= size;
                    if (less(size - 2)) pos = size - 1;
                    else if (size <= 4) pos = 1 + (size == 4 && less(1));
                    else if (predicted > 0 && !less(predicted) && less(predicted - 1)) pos = predicted;
                    else {
                        int len = size - 1;
                        if (len > 16 && less(len - 16)) pos = len - 16, len = 16;
                        while (len > 1) {
                            int half = len / 2;
                            if (less(pos + half - 1)) pos += half;
                            len -= half;
                        }
                    }
                    tails[pos] = key;
                }
                delta = pos - last;
                last = pos;
                rank[i] = pos;
            }
        };
        if (strict) run([](const T& x, const T& y) { return x < y; });
        else run([](const T& x, const T& y) { return !(y < x); });
        return tails.size();
    }
}

template<class T>
vector<int> lis_indices(const vector<T>& a, bool strict = true) {
    vector<int> rank(a.size());
    int length = lis_detail::ranks(a, strict, rank);
    vector<int> result(length);
    for (int i = int(a.size()) - 1; length > 0; --i)
        if (rank[i] == length - 1) result[--length] = i;
    return result;
}

template<class T>
vector<int> lis_membership(const vector<T>& a, bool strict = true) {
    int n = a.size();
    vector<int> rank(n);
    int length = lis_detail::ranks(a, strict, rank);
    if (length == n) return vector<int>(n, 2);
    if (length == 1) return vector<int>(n, 1);
    vector<int> next(length, -1), result(n);
    for (int i = n - 1; i >= 0; --i) {
        int k = rank[i];
        if (k + 1 < length) {
            int j = next[k + 1];
            if (j < 0 || (strict ? !(a[i] < a[j]) : a[j] < a[i])) continue;
        }
        if (next[k] < 0) result[i] = 2;
        else result[i] = result[next[k]] = 1;
        next[k] = i;
    }
    return result;
}

template<class U, class T>
pair<int, U> lis_count(const vector<T> &a, bool strict = true) {
    struct State {
        int length;
        U count;
        State(int length = 0, U count = U(0)): length(length), count(count) {}
        void operator+=(const State &other) {
            if (length < other.length) *this = other;
            else if (length == other.length) count += other.count;
        }
    };
    int n = a.size();
    if (n == 0) return {0, U(1)};
    vector<int> order(n), rank(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
    int kinds = 1;
    for (int i = 0; i < n; ++i) {
        if (i && a[order[i - 1]] < a[order[i]]) ++kinds;
        rank[order[i]] = kinds - 1;
    }
    BIT<State> bit(kinds);
    for (int k : rank) {
        auto best = bit.sum(k + !strict);
        if (best.length == 0) best.count = U(1);
        ++best.length;
        bit.add(k, best);
    }
    auto best = bit.sum(kinds);
    return {best.length, best.count};
}

#endif

/**
 * @brief 最長増加部分列
 */
