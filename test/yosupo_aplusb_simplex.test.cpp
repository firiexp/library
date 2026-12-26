#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../flow/max_flow/dinic.cpp"
#include "../flow/min_cost_flow/primaldual.cpp"
#include "../math/linear_algebra/simplex.cpp"

using Real = Simplex::Real;
using Status = Simplex::Status;

inline bool near(Real x, Real y) {
    return abs(x - y) < 1e-8L;
}

inline void check_solution(const vector<vector<Real>> &a, const vector<Real> &b, const vector<Real> &c,
                    const Simplex::Result &result, Real expected) {
    assert(result.status == Status::optimal && near(result.value, expected));
    assert(result.x.size() == c.size());
    for (Real x : result.x) assert(x >= 0);
    for (int i = 0; i < int(a.size()); ++i)
        assert(inner_product(a[i].begin(), a[i].end(), result.x.begin(), Real(0)) <= b[i] + 1e-8L);
    assert(near(inner_product(c.begin(), c.end(), result.x.begin(), Real(0)), expected));
}

inline void check_tiny(const vector<array<int, 3>> &rows, int c0, int c1) {
    vector<array<int, 3>> constraints = rows;
    constraints.push_back({-1, 0, 0});
    constraints.push_back({0, -1, 0});
    int best = 0, denominator = 0;
    for (int i = 0; i < int(constraints.size()); ++i) {
        auto [a, b, c] = constraints[i];
        for (int j = 0; j < i; ++j) {
            auto [d, e, f] = constraints[j];
            int det = a * e - b * d;
            if (!det) continue;
            int x = c * e - b * f, y = a * f - c * d;
            if (det < 0) { det = -det; x = -x; y = -y; }
            if (any_of(constraints.begin(), constraints.end(), [&](const auto &row) {
                return row[0] * x + row[1] * y > row[2] * det;
            })) continue;
            int objective = c0 * x + c1 * y;
            if (!denominator || objective * denominator > best * det) {
                denominator = det;
                best = objective;
            }
        }
    }

    vector<vector<Real>> a, dual_a(2);
    vector<Real> b, c{Real(c0), Real(c1)}, dual_c;
    for (auto [u, v, rhs] : rows) {
        a.push_back({Real(u), Real(v)});
        b.push_back(rhs);
        dual_a[0].push_back(-u);
        dual_a[1].push_back(-v);
        dual_c.push_back(-rhs);
    }
    auto primal = Simplex::solve(a, b, c);
    if (!denominator) {
        assert(primal.status == Status::infeasible);
    } else {
        Real value = Real(best) / denominator;
        check_solution(a, b, c, primal, value);
        vector<Real> dual_b{-Real(c0), -Real(c1)};
        check_solution(dual_a, dual_b, dual_c, Simplex::solve(dual_a, dual_b, dual_c), -value);
    }
}

inline void check_flow(int n, const vector<array<int, 4>> &edges, int limit) {
    Dinic<int, true> max_flow(n);
    PrimalDual<int, int> min_cost_flow(n);
    int m = edges.size();
    vector<vector<Real>> a(m, vector<Real>(m)), balance(n, vector<Real>(m));
    vector<Real> b(m), objective(m);
    for (int i = 0; i < m; ++i) {
        auto [u, v, cap, cost] = edges[i];
        max_flow.add_edge(u, v, cap);
        min_cost_flow.add_edge(u, v, cap, cost);
        a[i][i] = 1;
        b[i] = cap;
        balance[u][i] = 1;
        balance[v][i] = -1;
        objective[i] = -cost;
    }
    auto equal = [&](vector<Real> row, Real value) {
        a.push_back(row);
        b.push_back(value);
        for (auto &x : row) x = -x;
        a.push_back(std::move(row));
        b.push_back(-value);
    };
    for (int v = 1; v < n - 1; ++v) equal(balance[v], 0);
    int maximum = max_flow.flow(0, n - 1);
    check_solution(a, b, balance[0], Simplex::solve(a, b, balance[0]), maximum);
    auto [sent, cost] = min_cost_flow.flow(0, n - 1, limit);
    equal(balance[0], limit);
    auto result = Simplex::solve(a, b, objective);
    if (sent != limit) assert(result.status == Status::infeasible);
    else check_solution(a, b, objective, result, -cost);
}

inline void check_degenerate(int n, unsigned seed) {
    mt19937 gen(seed);
    int m = n + n / 2 + 1;
    vector<vector<Real>> a(m, vector<Real>(n));
    vector<Real> x(n), y(m), b(m), c(n);
    for (int i = 0; i < n; ++i) {
        if (i == 0 || gen() % 3) x[i] = 1 + gen() % 8;
        if (i == 0 || gen() % 3) y[i] = 1 + gen() % 8;
    }
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i == j) a[i][j] = (i % 3 ? 8 : -8) * m;
            else if (gen() % 16 == 0) a[i][j] = int(gen() % 5) - 2;
        }
        if (i >= n && i % 3 == 0) a[i] = a[i % n];
        b[i] = inner_product(a[i].begin(), a[i].end(), x.begin(), Real(0));
        for (int j = 0; j < n; ++j) c[j] += y[i] * a[i][j];
    }
    Real expected = inner_product(b.begin(), b.end(), y.begin(), Real(0));
    check_solution(a, b, c, Simplex::solve(a, b, c), expected);
}

int main() {
    check_tiny({{1, 1, 4}, {1, 0, 2}, {0, 1, 3}}, 3, 2);
    check_tiny({{1, 0, 4}, {0, 1, 4}, {-1, -1, -3}, {1, 1, 3}, {2, 2, 6}}, 2, 1);
    auto no_solution = [](const Simplex::Result &result, Status status) {
        assert(result.status == status && result.x.empty() && result.value == 0);
    };
    no_solution(Simplex::solve({{1}, {-1}}, {0, -1}, {1}), Status::infeasible);
    no_solution(Simplex::solve({{-1}}, {-1}, {1}), Status::unbounded);
    no_solution(Simplex::solve({}, {}, {1}), Status::unbounded);
    no_solution(Simplex::solve({{}}, {-1}, {}), Status::infeasible);
    check_solution({}, {}, {}, Simplex::solve({}, {}, {}), 0);
    check_solution({}, {}, {-1}, Simplex::solve({}, {}, {-1}), 0);
    check_solution({{}}, {0}, {}, Simplex::solve({{}}, {0}, {}), 0);
    vector<vector<Real>> beale{{0.5L, -5.5L, -2.5L, 9}, {0.5L, -1.5L, -0.5L, 1}, {1, 0, 0, 0}};
    vector<Real> b{0, 0, 1}, c{10, -57, -9, -24};
    check_solution(beale, b, c, Simplex::solve(beale, b, c), 1);
    for (int n : {3, 8, 10}) {
        vector<vector<Real>> a(n, vector<Real>(n));
        vector<Real> rhs(n), objective(n);
        for (int i = 0; i < n; ++i) {
            a[i][i] = 1;
            for (int j = 0; j < i; ++j) a[i][j] = 2 << (i - j);
            rhs[i] = i ? rhs[i - 1] * 5 : 5;
            objective[i] = 1 << (n - i - 1);
        }
        check_solution(a, rhs, objective, Simplex::solve(a, rhs, objective), rhs.back());
    }
    for (auto [n, seed] : vector<pair<int, int>>{{24, 5}, {32, 4}, {48, 6}, {48, 9}}) check_degenerate(n, seed);
    for (Real k : {1e5L, 1e12L, 1e15L}) {
        vector<vector<Real>> a{{1, -1}, {0, -1}};
        vector<Real> rhs{0, -1}, objective{k, 1 - k};
        no_solution(Simplex::solve(a, rhs, objective), Status::unbounded);
        a.push_back({0, 1});
        rhs.push_back(2);
        check_solution(a, rhs, objective, Simplex::solve(a, rhs, objective), 2);
        rhs.back() = 1 - 1e-8L;
        no_solution(Simplex::solve(a, rhs, objective), Status::infeasible);
    }
    mt19937 rng(742);
    for (int sparse : {0, 1}) {
        int n = 64;
        vector<vector<Real>> a(n, vector<Real>(n));
        vector<Real> rhs(n), objective(n);
        Real value = 0;
        for (int i = 0; i < n; ++i) {
            Real y = 1 + rng() % 10;
            for (int j = 0; j < n; ++j) {
                if (sparse && i != j && (i + 1) % n != j) continue;
                a[i][j] = i == j ? 1024 : 1 + rng() % 7;
                rhs[i] += (j + 1) * a[i][j];
                objective[j] += y * a[i][j];
            }
            value += y * rhs[i];
        }
        check_solution(a, rhs, objective, Simplex::solve(a, rhs, objective), value);
    }
    auto coefficient = [&] { return int(rng() % 11) - 5; };
    for (int trial = 0; trial < 500; ++trial) {
        vector<array<int, 3>> constraints{{1, 0, 6}, {0, 1, 6}};
        for (int i = 0; i < 5; ++i) constraints.push_back({coefficient(), coefficient(), coefficient()});
        check_tiny(constraints, coefficient(), coefficient());
    }
    for (int trial = 0; trial < 200; ++trial) {
        int n = 2 + rng() % 5;
        vector<array<int, 4>> edges;
        for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v)
            if (rng() % 2) edges.push_back({u, v, int(rng() % 4), coefficient()});
        check_flow(n, edges, rng() % 7);
    }
}
