#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_LINEAR_SYSTEM_DECOMPOSITION_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_LINEAR_SYSTEM_DECOMPOSITION_CPP

#include "gauss_jordan.cpp"

template<class T>
class LinearSystemDecomposition {
    struct Step {
        int swapped_row, column;
        T inverse;
        vector<T> factors;
        int first, last;
    };
    int rows, columns;
    vector<Step> steps;
    vector<vector<T>> kernel;

public:
    explicit LinearSystemDecomposition(vector<vector<T>> a, int variables = -1, bool build_basis = true)
        : rows(a.size()), columns(variables < 0 ? (rows ? a[0].size() : 0) : variables) {
        assert(variables >= -1);
        for ([[maybe_unused]] const auto &row : a) assert((int)row.size() == columns);
        steps.reserve(min(rows, columns));
        vector<int> pivots;
        elimination_detail::reduce(a, columns, [&](int pivot, int col, T inverse) {
            steps.push_back({pivot, col, inverse, vector<T>(rows, T(0)), 0, rows});
            return steps.back().factors.data();
        }, build_basis ? &pivots : nullptr);
        for (int r = 0; r < rank(); ++r) {
            auto &s = steps[r];
            while (s.first < r && s.factors[s.first] == T(0)) ++s.first;
            while (s.last > r + 1 && s.factors[s.last - 1] == T(0)) --s.last;
        }
        if (build_basis) kernel = elimination_detail::kernel_basis(a, columns, pivots);
    }

    int rank() const { return steps.size(); }
    const vector<vector<T>> &basis() const { return kernel; }

    optional<vector<T>> solve(vector<T> b) const {
        assert((int)b.size() == rows);
        for (int r = 0; r < rank(); ++r) {
            const auto &step = steps[r];
            swap(b[r], b[step.swapped_row]);
            b[r] *= step.inverse;
            elimination_detail::subtract(b, step.factors.data(), b[r], r + 1, step.last);
        }
        for (int i = rank(); i < rows; ++i) if (b[i] != T(0)) return nullopt;
        vector<T> result(columns, T(0));
        for (int r = rank() - 1; r >= 0; --r) {
            const auto &step = steps[r];
            result[step.column] = b[r];
            elimination_detail::subtract(b, step.factors.data(), b[r], step.first, r);
        }
        return result;
    }
};

#endif

/**
 * @brief 連立一次方程式の分解再利用
 */
