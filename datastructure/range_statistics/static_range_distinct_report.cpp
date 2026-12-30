#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_REPORT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_REPORT_CPP

#include "../internal/range_distinct.cpp"
#include "../static_range/static_range_minimum.cpp"

template<class Value>
class StaticRangeDistinctReport {
    static constexpr int block = 16;
    static_assert(block <= numeric_limits<unsigned>::digits);
    vector<int> prev, next_block;
    StaticRangeMinimum<pair<int, int>> rmq;
    int kinds, n;

public:
    explicit StaticRangeDistinctReport(const vector<Value>& values) {
        assert(values.size() <= size_t(numeric_limits<int>::max()));
        n = values.size();
        kinds = range_distinct_detail::previous(values, prev);
        if (kinds == n || kinds == 1) {
            vector<int>().swap(prev);
            return;
        }
        int count = n / block;
        vector<pair<int, int>> minima(count);
        for (int i = 0; i < count; ++i) {
            auto first = prev.begin() + i * block;
            minima[i] = {*min_element(first, first + block), i};
        }
        next_block.resize(count);
        for (int i = count - 1; i >= 0; --i) {
            int j = i + 1;
            while (j < count && minima[j].first >= i * block) j = next_block[j];
            next_block[i] = j;
        }
        rmq.build(std::move(minima));
    }

    template<class F>
    void enumerate(int l, int r, F&& visit) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (kinds == n) {
            for (int i = l; i < r; ++i) visit(i);
            return;
        }
        if (kinds == 1) {
            visit(l);
            return;
        }
        auto partial = [&](int a, int b) {
            for (int j = a; j < b; ++j)
                if (prev[j] < l) visit(j);
        };
        auto whole = [&](int i) {
            int start = i * block;
            unsigned positions = 0;
            for (int j = 0; j < block; ++j)
                positions |= unsigned(prev[start + j] < l) << j;
            while (positions) {
#if defined(__GNUC__) || defined(__clang__)
                visit(start + __builtin_ctz(positions));
#else
                visit(start + range_distinct_detail::popcount((positions & -positions) - 1));
#endif
                positions &= positions - 1;
            }
        };
        int begin = (unsigned(l) + block - 1) / block, end = r / block;
        if (begin >= end) {
            partial(l, r);
            return;
        }
        partial(l, begin * block);
        partial(end * block, r);
        array<pair<int, int>, numeric_limits<int>::digits> stack;
        int size = 0;
        stack[size++] = {begin, end};
        while (size) {
            auto [a, b] = stack[--size];
            while (a < b) {
                int i = a;
                a = next_block[i];
                if (rmq[i].first >= l) break;
                whole(i);
            }
            if (a >= b) continue;
            auto [p, i] = rmq.query(a, b);
            if (p >= l) continue;
            whole(i);
            int j = next_block[i];
            if (a < i) stack[size++] = {a, i};
            if (j < b) stack[size++] = {j, b};
            if (a < i && j < b && i - a < b - j)
                swap(stack[size - 2], stack[size - 1]);
        }
    }
};

#endif

/**
 * @brief 静的区間で各値が最初に現れる添字の列挙
 */
