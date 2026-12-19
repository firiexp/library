#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_REPORT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_REPORT_CPP

#include "../static_range/sparsetable.cpp"

template<class Value>
class StaticRangeDistinctReport {
    struct Minimum {
        using T = pair<int, int>;
        static T f(T a, T b) { return min(a, b); }
    };
    SparseTable<Minimum> rmq;

public:
    explicit StaticRangeDistinctReport(const vector<Value>& values) {
        int n = values.size();
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int a, int b) {
            if (values[a] < values[b]) return true;
            if (values[b] < values[a]) return false;
            return a < b;
        });
        vector<pair<int, int>> previous(n);
        for (int i = 0; i < n; ++i) {
            int j = order[i];
            int prev = i && !(values[order[i - 1]] < values[j]) ? order[i - 1] : -1;
            previous[j] = {prev, j};
        }
        rmq.build(previous);
    }

    template<class F>
    void enumerate(int l, int r, F&& visit) const {
        if (l == r) return;
        array<pair<int, int>, numeric_limits<int>::digits> stack;
        int size = 0;
        stack[size++] = {l, r};
        while (size) {
            auto [a, b] = stack[--size];
            auto [prev, i] = rmq.query(a, b);
            if (prev >= l) continue;
            visit(i);
            if (a < i) stack[size++] = {a, i};
            if (i + 1 < b) stack[size++] = {i + 1, b};
            if (a < i && i + 1 < b && i - a < b - i - 1)
                swap(stack[size - 2], stack[size - 1]);
        }
    }
};

#endif

/**
 * @brief 静的区間で各値が最初に現れる添字の列挙
 */
