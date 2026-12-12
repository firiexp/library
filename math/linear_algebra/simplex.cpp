#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SIMPLEX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SIMPLEX_CPP

class Simplex {
public:
    using Real = long double;
    enum class Status { optimal, infeasible, unbounded };
    struct Result {
        Status status;
        Real value;
        vector<Real> x;
    };

    static Result solve(const vector<vector<Real>> &a, const vector<Real> &b,
                        const vector<Real> &c, Real eps = 1e-12L) {
        assert(a.size() == b.size() && eps > 0);
        return Simplex(a, b, c, eps).solve_tableau();
    }

private:
    int m, n;
    Real eps;
    vector<int> basic, nonbasic;
    vector<vector<Real>> table;

    Simplex(const vector<vector<Real>> &a, const vector<Real> &b,
            const vector<Real> &c, Real eps)
        : m(b.size()), n(c.size()), eps(eps), basic(m), nonbasic(n + 1),
          table(m + 2, vector<Real>(n + 2)) {
        for (int i = 0; i < m; ++i) {
            assert(int(a[i].size()) == n);
            copy(a[i].begin(), a[i].end(), table[i].begin());
            basic[i] = n + i;
            table[i][n] = -1;
            table[i][n + 1] = b[i];
        }
        for (int j = 0; j < n; ++j) {
            nonbasic[j] = j;
            table[m][j] = -c[j];
        }
        nonbasic[n] = n + m;
        table[m + 1][n] = 1;
    }

    void pivot(int row, int col) {
        auto &selected = table[row];
        Real inverse = 1 / selected[col];
        for (int j = 0; j <= n + 1; ++j)
            if (j != col) selected[j] *= inverse;
        for (int i = 0; i <= m + 1; ++i) {
            if (i == row) continue;
            auto &current = table[i];
            Real factor = current[col];
            if (factor == 0) continue;
            for (int j = 0; j <= n + 1; ++j)
                if (j != col) current[j] -= factor * selected[j];
            current[col] = -factor * inverse;
        }
        selected[col] = inverse;
        swap(basic[row], nonbasic[col]);
    }

    bool optimize(int objective) {
        while (true) {
            int col = -1;
            for (int j = 0; j <= n; ++j) {
                if (objective == m && nonbasic[j] == n + m) continue;
                if (table[objective][j] < -eps && (col == -1 || nonbasic[j] < nonbasic[col])) col = j;
            }
            if (col == -1) return true;

            int row = -1;
            Real best = 0;
            for (int i = 0; i < m; ++i) {
                if (table[i][col] <= eps) continue;
                Real ratio = max(Real(0), table[i][n + 1]) / table[i][col];
                if (row == -1 || ratio < best || (ratio == best && basic[i] < basic[row])) {
                    row = i;
                    best = ratio;
                }
            }
            if (row == -1) return false;
            pivot(row, col);
        }
    }

    Result solve_tableau() {
        int row = -1;
        for (int i = 0; i < m; ++i) {
            if (table[i][n + 1] < -eps && (row == -1 || table[i][n + 1] < table[row][n + 1])) row = i;
        }
        if (row != -1) {
            pivot(row, n);
            if (!optimize(m + 1) || table[m + 1][n + 1] < -eps)
                return {Status::infeasible, 0, {}};
            for (int i = 0; i < m; ++i) {
                if (basic[i] != n + m) continue;
                int col = -1;
                for (int j = 0; j <= n; ++j) {
                    if (abs(table[i][j]) > eps && (col == -1 || nonbasic[j] < nonbasic[col])) col = j;
                }
                if (col != -1) {
                    table[i][n + 1] = 0;
                    pivot(i, col);
                }
                break;
            }
        }
        if (!optimize(m)) return {Status::unbounded, 0, {}};
        vector<Real> x(n);
        for (int i = 0; i < m; ++i)
            if (basic[i] < n) x[basic[i]] = max(Real(0), table[i][n + 1]);
        Real value = table[m][n + 1];
        return {Status::optimal, value, move(x)};
    }
};

#endif

/**
 * @brief 線形計画法(二段階単体法)
 */
