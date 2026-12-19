#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP

template<class T>
class StaticRangeMinimum {
    static constexpr int width = 16;
    vector<T> values, prefix, suffix;
    vector<vector<T>> table;

    void build(vector<T> a) {
        int n = a.size();
        if (!n) return;
        table.resize(32 - __builtin_clz(n));
        table[0] = std::move(a);
        for (int k = 1; k < (int)table.size(); ++k) {
            int half = 1 << (k - 1);
            table[k].resize(n - 2 * half + 1);
            for (int i = 0; i < (int)table[k].size(); ++i)
                table[k][i] = min(table[k - 1][i], table[k - 1][i + half]);
        }
    }

    T minimum(int l, int r) const {
        int k = 31 - __builtin_clz(r - l);
        return min(table[k][l], table[k][r - (1 << k)]);
    }

public:
    explicit StaticRangeMinimum(vector<T> a) {
        int n = a.size();
        if (n <= (1 << 18)) {
            build(std::move(a));
            return;
        }
        values = std::move(a);
        prefix.resize(n);
        suffix.resize(n);
        vector<T> minima;
        minima.reserve((n - 1) / width + 1);
        for (int l = 0; l < n;) {
            int r = l + min(width, n - l);
            prefix[l] = values[l];
            for (int i = l + 1; i < r; ++i) prefix[i] = min(prefix[i - 1], values[i]);
            suffix[r - 1] = values[r - 1];
            for (int i = r - 1; i > l; --i) suffix[i - 1] = min(suffix[i], values[i - 1]);
            minima.push_back(suffix[l]);
            l = r;
        }
        build(std::move(minima));
    }

    T query(int l, int r) const {
        if (values.empty()) return minimum(l, r);
        int first = l / width, last = (r - 1) / width;
        if (first == last) return *min_element(values.begin() + l, values.begin() + r);
        T best = min(suffix[l], prefix[r - 1]);
        if (first + 1 < last) best = min(best, minimum(first + 1, last));
        return best;
    }
};

#endif

/**
 * @brief 静的区間最小値(Static RMQ)
 */
