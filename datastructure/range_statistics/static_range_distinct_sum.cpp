#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_SUM_CPP

#include "../wavelet_matrix/weighted_wavelet_matrix.cpp"

template<class T, class U>
class StaticRangeDistinctSum {
    int n;
    WeightedWaveletMatrix<int, U> previous;
    vector<int> limit, count;
    vector<U> prefix;

public:
    template<class F>
    StaticRangeDistinctSum(const vector<T> &values, F weight) : n(values.size()) {
        vector<int> prev(n);
        int kinds = 0;
        if constexpr (is_integral<T>::value && !is_same<T, bool>::value && sizeof(T) <= 8) {
            vector<T> keys;
            wavelet_matrix_detail::compress_values(values, prev, keys);
            kinds = keys.size();
        } else {
            vector<int> order(n);
            iota(order.begin(), order.end(), 0);
            sort(order.begin(), order.end(), [&](int a, int b) { return values[a] < values[b]; });
            for (int i = 0; i < n; ++i) {
                if (!i || values[order[i - 1]] < values[order[i]]) ++kinds;
                prev[order[i]] = kinds - 1;
            }
        }
        if (kinds == 1) {
            prefix.push_back(weight(values[0]));
            return;
        }
        if (kinds == n) {
            prefix.resize(n + 1);
            for (int i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + weight(values[i]);
            return;
        }
        limit.resize(n + 1);
        {
            vector<int> last(kinds, -1);
            for (int i = 0; i < n; ++i) {
                int id = prev[i];
                prev[i] = last[id];
                if (prev[i] >= 0) limit[prev[i] + 1] = 1;
                last[id] = i;
            }
        }
        int repeated = n - kinds;
        bool compact = 3LL * kinds >= n;
        vector<int> positions;
        positions.reserve(repeated + 1);
        if (!compact) positions.push_back(-1);
        limit[0] = positions.size();
        for (int i = 0; i < n; ++i) {
            if (limit[i + 1]) positions.push_back(i);
            limit[i + 1] = positions.size();
        }
        vector<U> weights;
        if (compact) {
            prefix.resize(n + 1);
            count.resize(n + 1);
            weights.reserve(repeated);
            for (int i = 0; i < n; ++i) {
                U x = weight(values[i]);
                prefix[i + 1] = prefix[i];
                if (prev[i] < 0) prefix[i + 1] += x;
                else {
                    prev[weights.size()] = limit[prev[i]];
                    weights.push_back(x);
                }
                count[i + 1] = weights.size();
            }
            prev.resize(repeated);
        } else {
            weights.reserve(n);
            for (int i = 0; i < n; ++i) {
                weights.push_back(weight(values[i]));
                prev[i] = prev[i] < 0 ? 0 : limit[prev[i]];
            }
        }
        previous.build_from_index(prev, positions, weights);
    }

    U sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (prefix.empty()) return previous.count_sum_less_index(l, r, limit[l]).sum;
        if (prefix.size() == 1) return l == r ? U() : prefix[0];
        U result = prefix[r] - prefix[l];
        if (!limit.empty()) result += previous.count_sum_less_index(count[l], count[r], limit[l]).sum;
        return result;
    }
};

#endif

/**
 * @brief 静的区間の重複を除いた値の重み和
 */
