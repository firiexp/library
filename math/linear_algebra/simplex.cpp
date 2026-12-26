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
        assert(b.size() + c.size() <= size_t(numeric_limits<int>::max() - 2));
        Simplex lp(b.size(), c.size(), eps);
        auto best = lp.run(a, b, c, {});
        if (best.status == Status::infeasible || !lp.raised_tolerance()) return best;
        auto [error, primal] = lp.violation(a, b, c, best, {});
        if (error <= eps) return best;
        vector<Real> divisor(b.size());
        for (int i = 0; i < lp.m; ++i) {
            divisor[i] = max(Real(1), abs(b[i]));
            for (Real v : a[i]) divisor[i] = max(divisor[i], abs(v));
            divisor[i] = ldexp(Real(1), ilogb(divisor[i]));
        }
        auto retry = lp.run(a, b, c, divisor);
        auto [retry_error, retry_primal] = lp.violation(a, b, c, retry, divisor);
        if (primal <= eps && best.value > retry.value && retry_primal > eps) return best;
        if (isfinite(retry_error) && (isnan(error) || retry_error < error) &&
            (best.status == Status::optimal || retry_error <= sqrt(eps))) return retry;
        return best;
    }

private:
    int m, n;
    Real eps;
    vector<int> basic, nonbasic;
    vector<Real> table;
    vector<int> active;

    Real *line(int i) {
        return table.data() + size_t(i) * (n + 2);
    }

    Simplex(int m, int n, Real eps)
        : m(m), n(n), eps(eps), basic(m), nonbasic(n + 1), active(n + 2) {
        table.reserve((size_t(m) + 4) * (n + 2));
    }

    Result run(const vector<vector<Real>> &a, const vector<Real> &b,
               const vector<Real> &c, const vector<Real> &divisor) {
        table.clear();
        for (int i = 0; i < m; ++i) {
            assert(a[i].size() == c.size());
            table.insert(table.end(), a[i].begin(), a[i].end());
            table.push_back(-1);
            table.push_back(b[i]);
            if (!divisor.empty()) {
                for (int j = 0; j < n; ++j) line(i)[j] /= divisor[i];
                line(i)[n + 1] /= divisor[i];
            }
            basic[i] = n + i;
        }
        table.resize(size_t(m + 2) * (n + 2));
        for (int j = 0; j < n; ++j) {
            nonbasic[j] = j;
            line(m)[j] = -c[j];
        }
        nonbasic[n] = n + m;
        line(m + 1)[n] = 1;
        return solve_tableau();
    }

    bool raised_tolerance() {
        if (table.size() == size_t(m + 2) * (n + 2)) return false;
        Real *tolerance = line(m + 2) + n + 2;
        return *max_element(tolerance, tolerance + n + 1) > eps;
    }

    pair<Real, Real> violation(const vector<vector<Real>> &a, const vector<Real> &b,
                               const vector<Real> &c, const Result &r, const vector<Real> &divisor) {
        if (r.status != Status::optimal) {
            Real inf = numeric_limits<Real>::infinity();
            return {inf, inf};
        }
        vector<Real> y(m), reduced = c;
        for (int j = 0; j <= n; ++j) {
            int i = nonbasic[j] - n;
            if (i < 0 || i >= m) continue;
            y[i] = max(Real(0), line(m)[j]);
            if (!divisor.empty()) y[i] /= divisor[i];
        }
        Real error = abs(r.value - inner_product(c.begin(), c.end(), r.x.begin(), Real(0)));
        Real primal = error;
        error = max(error, abs(r.value - inner_product(b.begin(), b.end(), y.begin(), Real(0))));
        for (int i = 0; i < m; ++i) {
            Real lhs = inner_product(a[i].begin(), a[i].end(), r.x.begin(), Real(0));
            primal = max(primal, lhs - b[i]);
            if (y[i] != 0) {
                for (int j = 0; j < n; ++j) reduced[j] -= a[i][j] * y[i];
            }
        }
        for (Real v : reduced) error = max(error, v);
        return {max(error, primal), primal};
    }

    template<bool weighted>
    void pivot(int row, int col, int last) {
        Real *selected = line(row);
        Real inverse = 1 / selected[col];
        if (inverse > 0 && selected[n + 1] < 0) selected[n + 1] = 0;
        if constexpr (!weighted) selected[n] = 0;
        selected[col] = 1;
        int count = 0;
        for (int j = 0; j <= n + 1; ++j) {
            if (selected[j] == 0) continue;
            selected[j] *= inverse;
            if (selected[j] != 0) active[count++] = j;
        }
        if constexpr (weighted) {
            Real *weight = line(m + 2), *tolerance = weight + n + 2;
            Real w = weight[col];
            Real err = (m + n + 1) * numeric_limits<Real>::epsilon() * abs(line(m)[col]);
            weight[col] = 1;
            tolerance[col] = eps;
            Real max_w = 1;
            for (int k = 0; k < count; ++k) {
                int j = active[k];
                if (j > n) break;
                Real v = abs(selected[j]);
                weight[j] = max(weight[j], w * v);
                max_w = max(max_w, weight[j]);
                if (j != col) tolerance[j] = max(tolerance[j], err * v);
            }
            if (!(max_w <= Real(1e100L))) {
                for (int j = 0; j <= n; ++j) weight[j] = 1;
            }
        }
        for (int i = 0; i <= last; ++i) {
            if (i == row) continue;
            Real *current = line(i);
            Real factor = current[col];
            if (factor == 0) continue;
            current[col] = 0;
            if (count <= (n + 2) / 2) {
                for (int k = 0; k < count; ++k) {
                    int j = active[k];
                    current[j] -= factor * selected[j];
                }
            } else {
                for (int j = 0; j <= n + 1; ++j) current[j] -= factor * selected[j];
            }
        }
        swap(basic[row], nonbasic[col]);
    }

    template<bool weighted>
    bool optimize(int objective) {
        Real *cost = line(objective);
        Real *weight = weighted ? line(m + 2) : nullptr;
        Real *tolerance = weighted && objective == m ? weight + n + 2 : nullptr;
        int budget = m + n, stalled = 0;
        while (true) {
            int col = -1;
            for (int j = 0; j < n + int(weighted); ++j) {
                if (weighted && objective == m && nonbasic[j] == n + m) continue;
                if (cost[j] >= -(tolerance ? tolerance[j] : eps)) continue;
                if (col == -1) col = j;
                else if (!budget) {
                    if (nonbasic[j] < nonbasic[col]) col = j;
                } else if (weighted) {
                    Real lhs = cost[j] * weight[col], rhs = cost[col] * weight[j];
                    bool better = isfinite(lhs) && isfinite(rhs)
                                      ? lhs < rhs
                                      : cost[j] / weight[j] < cost[col] / weight[col];
                    if (better) col = j;
                } else if (cost[j] < cost[col]) {
                    col = j;
                }
            }
            if (col == -1) return true;

            int row = -1;
            Real best = 0, pivot_size = 0, limit = numeric_limits<Real>::infinity();
            for (int i = 0; i < m; ++i) {
                Real *p = line(i);
                Real v = p[col];
                if (v <= eps) continue;
                Real rhs = max(Real(0), p[n + 1]);
                Real ratio = rhs / v;
                if (ratio > limit) continue;
                Real bound = weighted && budget ? (rhs + eps) / v : ratio;
                limit = min(limit, bound);
                if (row != -1 && best <= bound && (!weighted || basic[i] != n + m)) {
                    if (weighted && basic[row] == n + m) continue;
                    if (budget && v != pivot_size ? v < pivot_size : basic[i] > basic[row]) continue;
                }
                row = i;
                best = ratio;
                pivot_size = v;
            }
            if (row == -1) return false;
            if (budget) {
                stalled = best <= eps ? stalled + 1 : 0;
                budget = stalled > n ? 0 : budget - 1;
            }
            pivot<weighted>(row, col, objective);
        }
    }

    Result solve_tableau() {
        int row = -1;
        for (int i = 0; i < m; ++i) {
            if (line(i)[n + 1] < -eps && (row == -1 || line(i)[n + 1] < line(row)[n + 1])) row = i;
        }
        bool use_weights = row != -1;
        for (int i = 0; i < m && !use_weights; ++i)
            for (int j = 0; j < n; ++j)
                if (line(i)[j] != 0 && abs(line(i)[j]) != 1) {
                    use_weights = true;
                    break;
                }
        if (use_weights) {
            table.resize(table.size() + n + 2, 1);
            table.resize(table.size() + n + 2, eps);
            Real *weight = line(m + 2);
            for (int i = 0; i < m; ++i)
                for (int j = 0; j < n; ++j) weight[j] = max(weight[j], abs(line(i)[j]));
        }
        if (row != -1) {
            pivot<true>(row, n, m + 1);
            if (!optimize<true>(m + 1) || line(m + 1)[n + 1] < -eps)
                return {Status::infeasible, 0, {}};
            for (int i = 0; i < m; ++i) {
                if (basic[i] != n + m) continue;
                int col = -1;
                for (int j = 0; j <= n; ++j) {
                    if (abs(line(i)[j]) > eps && (col == -1 || abs(line(i)[j]) > abs(line(i)[col]))) col = j;
                }
                if (col != -1) {
                    line(i)[n + 1] = 0;
                    pivot<true>(i, col, m);
                }
                break;
            }
        }
        bool bounded = use_weights ? optimize<true>(m) : optimize<false>(m);
        if (!bounded) return {Status::unbounded, 0, {}};
        vector<Real> x(n);
        for (int i = 0; i < m; ++i)
            if (basic[i] < n) x[basic[i]] = max(Real(0), line(i)[n + 1]);
        Real value = line(m)[n + 1];
        return {Status::optimal, value, std::move(x)};
    }
};

#endif

/**
 * @brief 線形計画法(二段階単体法)
 */
