#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../math/linear_algebra/gauss_jordan.cpp"
#include "../math/linear_algebra/inverse_matrix.cpp"
#include "../math/linear_algebra/matrix_determinant.cpp"
#include "../math/linear_algebra/matrix_rank.cpp"
#include "../math/linear_algebra/solve_linear_system.cpp"
#include "../math/linear_algebra/linear_system_decomposition.cpp"
#include "../math/linear_algebra/sparse_matrix_determinant.cpp"
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_base.cpp"
#include "../math/linear_algebra/matrix_determinant_mod.cpp"

#include "../math/modular/modint_arbitrary.cpp"

inline ll permutation_determinant(const vector<vector<ll>>& a, int mod) {
    int n = a.size();
    vector<int> p(n);
    iota(p.begin(), p.end(), 0);
    ll ans = 0;
    do {
        ll term = 1 % mod;
        int inversions = 0;
        for (int i = 0; i < n; ++i) {
            ll x = (a[i][p[i]] % mod + mod) % mod;
            term = term * x % mod;
            for (int j = 0; j < i; ++j) inversions += p[j] > p[i];
        }
        ans = (ans + (inversions & 1 ? -term : term)) % mod;
    } while (next_permutation(p.begin(), p.end()));
    return ans < 0 ? ans + mod : ans;
}

inline void check(const vector<vector<ll>>& a, int mod) {
    auto original = a;
    ll result = matrix_determinant_mod(a, mod);
    assert(a == original);
    assert(0 <= result && result < mod);
    assert(result == permutation_determinant(a, mod));
}

template<class Mint>
inline void check_modint(const vector<vector<ll>>& a) {
    int n = a.size();
    vector<vector<Mint>> values(n, vector<Mint>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) values[i][j] = a[i][j];
    }
    auto original = values;
    auto result = matrix_determinant_mod(values);
    static_assert(is_same_v<decltype(result), Mint>);
    ll expected = permutation_determinant(a, Mint::get_mod());
    assert(result.value() == expected);
    assert(result * 2 + 3 == Mint(expected * 2 + 3));
    assert(values == original);
}

template<class T>
inline void check_prime_field_matrices() {
    using Matrix = vector<vector<T>>;
    Matrix empty;
    assert(gauss_jordan(empty) == 0 && matrix_rank(empty) == 0);
    assert(matrix_determinant(empty) == T(1) && inverse_matrix(empty).empty());
    auto free = solve_linear_system<T>({}, {}, 2);
    Matrix both_free{{1, 0}, {0, 1}};
    LinearSystemDecomposition<T> no_rows({}, 2);
    assert(free && free->particular == vector<T>(2) && free->basis == both_free);
    assert(no_rows.rank() == 0 && no_rows.basis() == both_free);
    assert(no_rows.solve({}) == free->particular);
    SparseMatrix<T> sparse_empty;
    assert(sparse_matrix_determinant(sparse_empty, 1) == T(1));
    assert(sparse_matrix_minimal_polynomial(sparse_empty, 1) == vector<T>{1});

    for (int mask = 0; mask < 81; ++mask) {
        int a = mask % 3 - 1, b = mask / 3 % 3 - 1;
        int c = mask / 9 % 3 - 1, d = mask / 27 - 1;
        int det = a * d - b * c;
        int rank = det ? 2 : int(a || b || c || d);
        Matrix matrix{{a, b}, {c, d}};
        Matrix reduced = matrix;
        assert(gauss_jordan(reduced) == rank && matrix_rank(matrix) == rank);
        assert(matrix_determinant(matrix) == T(det));
        auto inverse = inverse_matrix(matrix);
        if (det) {
            assert(reduced == both_free);
            Matrix adjugate{{d, -b}, {-c, a}};
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < 2; ++j) assert(inverse[i][j] * T(det) == adjugate[i][j]);
            }
        } else {
            assert(inverse.empty() && reduced[1] == vector<T>(2));
        }

        LinearSystemDecomposition system(matrix);
        assert(system.rank() == rank && int(system.basis().size()) == 2 - rank);
        for (int x = -1; x <= 1; ++x) {
            for (int y = -1; y <= 1; ++y) {
                vector<T> rhs{x, y};
                bool consistent = rank == 2 || (rank == 0 ? x == 0 && y == 0
                                                          : a * y == c * x && b * y == d * x);
                auto answer = solve_linear_system(matrix, rhs);
                auto repeated = system.solve(rhs);
                assert(bool(answer) == consistent && bool(repeated) == consistent);
                if (!answer) continue;
                assert(answer->rank == rank && answer->basis == system.basis());
                assert(answer->particular == *repeated);
                auto product = [&](const vector<T>& v) {
                    return vector<T>{T(a) * v[0] + T(b) * v[1], T(c) * v[0] + T(d) * v[1]};
                };
                assert(product(*repeated) == rhs);
                for (const auto& v : answer->basis) {
                    assert(v != vector<T>(2) && product(v) == vector<T>(2));
                }
                if (rank == 0) assert(answer->basis == both_free);
            }
        }

        SparseMatrix<T> sparse{{{0, a}, {1, b}}, {{0, c}, {1, d}}};
        assert(sparse_matrix_determinant(sparse, mask) == T(det));
        vector<T> polynomial = (a == d && !b && !c) ? vector<T>{-a, 1} : vector<T>{det, -a - d, 1};
        assert(sparse_matrix_minimal_polynomial(sparse, mask) == polynomial);
    }
}


template<class Mint>
inline void check_modint_cases() {
    if (Mint::get_mod() == 998244353 || Mint::get_mod() == INT_MAX) check_prime_field_matrices<Mint>();
    check_modint<Mint>({});
    check_modint<Mint>({{0}});
    check_modint<Mint>({{2, 1}, {3, 2}});
    check_modint<Mint>({{0, 1}, {1, 0}});
    check_modint<Mint>({{1, 2}, {2, 4}});
    check_modint<Mint>({{LLONG_MIN, LLONG_MAX}, {LLONG_MAX, LLONG_MIN}});
    mt19937_64 rng(7901);
    for (int tc = 0; tc < 200; ++tc) {
        int n = rng() % 7;
        vector<vector<ll>> a(n, vector<ll>(n));
        for (auto& row : a) for (auto& x : row) {
            x = rng() & LLONG_MAX;
            if (rng() & 1) x = -x;
        }
        check_modint<Mint>(a);
    }
}

inline void check_rank_one() {
    mt19937_64 rng(613002);
    for (int mod : {1, 2, 6, 1 << 30, 998244353, INT_MAX - 1, INT_MAX}) {
        for (int n : {15, 16, 17, 31, 32, 33, 65, 128}) {
            vector<vector<ll>> a(n, vector<ll>(n));
            vector<ll> u(n), v(n);
            ll expected = 1 % mod;
            for (int i = 0; i < n; ++i) {
                u[i] = rng() % mod;
                v[i] = rng() % mod;
                expected = (expected + u[i] * v[i]) % mod;
            }
            for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
                a[i][j] = u[i] * v[j] + (i == j);
            assert(matrix_determinant_mod(a, mod) == expected);
            swap(a.front(), a.back());
            assert(matrix_determinant_mod(a, mod) == (mod - expected) % mod);
            a[1] = a.back();
            assert(matrix_determinant_mod(a, mod) == 0);
        }
    }
}

inline void self_check() {
    check_rank_one();
    check_modint_cases<modint<1>>();
    check_modint_cases<modint<6>>();
    check_modint_cases<modint<998244353>>();
    check_modint_cases<modint<INT_MAX>>();
    for (int mod : {1, 6, 12, 998244353, INT_MAX}) {
        dynamic_mint::set_mod(mod);
        check_modint_cases<dynamic_mint>();
    }
    assert(matrix_determinant_mod({{2, 1}, {3, 2}}, 6) == 1);
    check({{0, 1, 2}, {1836311903, 0, 5}, {1134903170, 7, 0}}, INT_MAX);
    for (int mod : {1 << 30, INT_MAX}) {
        check({{1, mod - 1}, {mod - 1, 1}}, mod);
        check({{1, mod - 1}, {1, mod - 2}}, mod);
    }
    for (int mod : {1, 2, 6, 12, 1000000000, INT_MAX}) {
        check({}, mod);
        check({{0}}, mod);
        check({{0, 1}, {1, 0}}, mod);
        check({{1, 2, 3}, {0, 0, 0}, {4, 5, 6}}, mod);
        check({{1, 2}, {2, 4}}, mod);
        check({{LLONG_MIN, LLONG_MAX}, {LLONG_MAX, LLONG_MIN}}, mod);
    }
    for (int mod = 1; mod <= 16; ++mod) {
        for (int code = 0; code < mod * mod * mod * mod; ++code) {
            int rest = code;
            vector<vector<ll>> a(2, vector<ll>(2));
            for (auto& row : a) for (auto& x : row) {
                x = rest % mod;
                rest /= mod;
            }
            check(a, mod);
        }
    }
    mt19937_64 rng(79);
    for (int tc = 0; tc < 3000; ++tc) {
        int n = rng() % 7, mod = 1 + rng() % INT_MAX;
        vector<vector<ll>> a(n, vector<ll>(n));
        for (auto& row : a) for (auto& x : row) {
            x = rng() & LLONG_MAX;
            if (rng() & 1) x = -x;
        }
        if (n && tc % 7 == 0) a[rng() % n] = a[rng() % n];
        check(a, mod);
    }
}

int main() {
    self_check();
}
