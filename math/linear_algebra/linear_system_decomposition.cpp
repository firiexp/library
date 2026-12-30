#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_LINEAR_SYSTEM_DECOMPOSITION_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_LINEAR_SYSTEM_DECOMPOSITION_CPP

#include "gauss_jordan.cpp"

template<class T>
class LinearSystemDecomposition {
    struct Step {
        int swapped_row, column;
        T inverse;
        elimination_detail::Factors<T> factors;
    };
    using Wide = elimination_detail::Wide;
    Wide work = 0;
    int rows, columns;
    vector<Step> steps;
    vector<vector<T>> kernel;
    inline static constexpr unsigned mod = elimination_detail::canonical_mod<T>;
    inline static constexpr Wide batch = elimination_detail::batch_size(mod);

    template<class U>
    optional<vector<T>> substitute(vector<U> &v) const {
        constexpr bool delayed = !is_same_v<U, T>;
        auto get = [&](int i) {
            if constexpr (delayed) {
                T x(0);
                x.value() = v[i] % mod;
                return x;
            } else return v[i];
        };
        Wide count = 0;
        auto apply = [&](const Step &s, T x, int l, int r) {
            if (l >= r || x == T(0)) return;
            auto src = s.factors.values.data() + (l - s.factors.first);
            if constexpr (delayed) {
                elimination_detail::add(v.data() + l, src, mod - x.value(), r - l);
                if (++count == batch) {
                    for (auto &y : v) y %= mod;
                    count = 0;
                }
            } else {
                elimination_detail::subtract(v.data() + l, src, x, r - l);
            }
        };
        for (int r = 0; r < rank(); ++r) {
            const auto &s = steps[r];
            swap(v[r], v[s.swapped_row]);
            T x = get(r) * s.inverse;
            if constexpr (delayed) v[r] = x.value();
            else v[r] = x;
            apply(s, x, max(r + 1, s.factors.first), s.factors.end());
        }
        for (int i = rank(); i < rows; ++i) if (get(i) != T(0)) return nullopt;
        vector<T> result(columns, T(0));
        for (int r = rank() - 1; r >= 0; --r) {
            const auto &s = steps[r];
            result[s.column] = get(r);
            apply(s, result[s.column], s.factors.first, min(r, s.factors.end()));
        }
        return result;
    }

public:
    explicit LinearSystemDecomposition(vector<vector<T>> a, int variables = -1, bool build_basis = true)
        : rows(a.size()), columns(variables < 0 ? (rows ? a[0].size() : 0) : variables) {
        assert(variables >= -1);
        for ([[maybe_unused]] const auto &row : a) assert((int)row.size() == columns);
        steps.reserve(min(rows, columns));
        vector<int> pivots;
        elimination_detail::reduce(a, columns, [&](int pivot, int col, T inverse) {
            steps.push_back({pivot, col, inverse, {}});
            return &steps.back().factors;
        }, build_basis ? &pivots : nullptr);
        for (const auto &s : steps) work += s.factors.values.size();
        if (build_basis) kernel = elimination_detail::kernel_basis(a, columns, pivots);
    }

    int rank() const { return steps.size(); }
    const vector<vector<T>> &basis() const { return kernel; }

    optional<vector<T>> solve(vector<T> b) const {
        assert((int)b.size() == rows);
        if constexpr (mod > 2) {
            if (work > rows * (8 + 2 * Wide(rank()) / batch)) {
                vector<Wide> acc(rows);
                for (int i = 0; i < rows; ++i) acc[i] = b[i].value();
                return substitute(acc);
            }
        }
        return substitute(b);
    }
};

#endif

/**
 * @brief 連立一次方程式の分解再利用
 */
