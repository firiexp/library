#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_CPP

#include "offline_range_distinct.cpp"
#include "../wavelet_matrix/wavelet_matrix.cpp"

template<class T>
class StaticRangeDistinct {
    WaveletMatrix<int> previous;
    vector<int> boundaries;
    int kinds;

public:
    explicit StaticRangeDistinct(const vector<T>& values) {
        int n = values.size();
        vector<int> prev;
        kinds = offline_range_distinct_detail::previous(values, prev);
        if (kinds == n || kinds == 1) return;
        boundaries.assign(n + 1, 0);
        for (int p : prev) if (p >= 0) boundaries[p + 1] = 1;
        vector<int> vals;
        vals.reserve(n - kinds + 1);
        vals.push_back(-1);
        for (int l = 0; l <= n; ++l) {
            if (boundaries[l]) vals.push_back(l - 1);
            boundaries[l] = vals.size();
        }
        for (int &p : prev) p = p < 0 ? 0 : boundaries[p];
        previous.build_from_index(prev, vals);
    }

    int count(int l, int r) const {
        if (boundaries.empty()) return min(kinds, r - l);
        return previous.count_less_index(l, r, boundaries[l]);
    }
};

#endif

/**
 * @brief 静的区間の種類数
 */
