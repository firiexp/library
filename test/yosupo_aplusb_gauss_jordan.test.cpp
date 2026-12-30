#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 3;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/linear_algebra/gauss_jordan.cpp"
#include "../math/linear_algebra/inverse_matrix.cpp"
#include "../math/linear_algebra/linear_system_decomposition.cpp"
#include "../math/linear_algebra/matrix_determinant.cpp"
#include "../math/linear_algebra/matrix_rank.cpp"

inline set<vector<mint>, bool (*)(const vector<mint>&, const vector<mint>&)> row_space(
        const vector<vector<mint>>& a, int width) {
    auto less = [](const vector<mint>& x, const vector<mint>& y) {
        for (int i = 0; i < (int)x.size(); ++i) {
            if (x[i] != y[i]) return x[i].val < y[i].val;
        }
        return false;
    };
    set<vector<mint>, bool (*)(const vector<mint>&, const vector<mint>&)> span(less);
    span.insert(vector<mint>(width));
    for (const auto& row : a) {
        vector<vector<mint>> previous(span.begin(), span.end());
        for (auto v : previous) {
            for (int c = 1; c < MOD; ++c) {
                for (int j = 0; j < width; ++j) v[j] += row[j];
                span.insert(v);
            }
        }
    }
    return span;
}

inline void check(vector<vector<mint>> a, bool extended) {
    auto original = a;
    int h = a.size(), w = a[0].size(), coefficients = w - (extended && w > 0);
    int rank = gauss_jordan(a, extended), previous = -1;
    assert(row_space(original, w) == row_space(a, w));
    int cardinality = 1;
    for (int i = 0; i < rank; ++i) cardinality *= MOD;
    assert((int)row_space(original, coefficients).size() == cardinality);
    for (int i = 0; i < h; ++i) {
        int pivot = 0;
        while (pivot < coefficients && a[i][pivot] == mint(0)) ++pivot;
        if (i >= rank) {
            assert(pivot == coefficients);
            continue;
        }
        assert(previous < pivot && pivot < coefficients);
        assert(a[i][pivot] == mint(1));
        for (int j = 0; j < h; ++j) if (j != i) assert(a[j][pivot] == mint(0));
        previous = pivot;
    }
    auto reduced = a;
    assert(gauss_jordan(a, extended) == rank && a == reduced);
}

template<class T>
inline void check_extended() {
    vector<vector<T>> a{{1, -1, 0, -1}, {1, -2, 0, 0}, {0, 0, 0, 0}};
    int rank = gauss_jordan(a, true);
    vector<vector<T>> expected{{1, 0, 0, -2}, {0, 1, 0, -1}, {0, 0, 0, 0}};
    assert(rank == 2 && a == expected);
}

template<class T>
inline void compare_reduction(const vector<vector<T>>& a, mt19937& rng) {
    int h = a.size(), w = h ? a[0].size() : 0;
    auto b = a;
    for (int i = 0; i < h; ++i) {
        b[i].resize(w + 2 + h);
        for (int j = 0; j < w; ++j) b[i][w] += a[i][j] * T(j + 1);
        b[i][w + 1] = rng();
        b[i][w + 2 + i] = 1;
    }
    auto ref = b;
    T det = 1;
    vector<int> pivot;
    for (int j = 0; j < w; ++j) {
        int r = pivot.size(), p = r;
        while (p < h && ref[p][j] == T(0)) ++p;
        if (p == h) continue;
        pivot.push_back(j);
        if (p != r) {
            swap(ref[p], ref[r]);
            det = -det;
        }
        det *= ref[r][j];
        T inv = T(1) / ref[r][j];
        for (T& v : ref[r]) v *= inv;
        for (int i = 0; i < h; ++i) if (i != r) {
            T t = ref[i][j];
            for (int k = 0; k < (int)ref[i].size(); ++k) ref[i][k] -= ref[r][k] * t;
        }
    }
    int rank = pivot.size();
    assert(matrix_rank(a) == rank);
    if (h == w) {
        assert(matrix_determinant(a) == (rank == h ? det : T(0)));
        vector<vector<T>> inverse;
        if (rank == h) for (auto& row : ref) inverse.emplace_back(row.begin() + w + 2, row.end());
        assert(inverse_matrix(a) == inverse);
    }
    const LinearSystemDecomposition system(a);
    const LinearSystemDecomposition direct(a, w, false);
    assert(system.rank() == rank && direct.rank() == rank);
    assert(direct.basis().empty());
    for (int col : {w, w + 1}) {
        auto reduced = a;
        vector<T> rhs(h), expected(w);
        for (int i = 0; i < h; ++i) reduced[i].push_back(rhs[i] = b[i][col]);
        int r = gauss_jordan(reduced, true);
        assert(r == rank);
        for (int i = 0; i < h; ++i) {
            assert(equal(ref[i].begin(), ref[i].begin() + w, reduced[i].begin()));
            assert(reduced[i].back() == ref[i][col]);
        }
        for (int i = 0; i < rank; ++i) expected[pivot[i]] = ref[i][col];
        bool consistent = true;
        for (int i = rank; i < h; ++i) if (ref[i][col] != T(0)) consistent = false;
        auto solved = system.solve(rhs);
        assert(direct.solve(rhs) == solved);
        assert(bool(solved) == consistent && (!solved || *solved == expected));
    }
}

template<class T>
inline void check_batches() {
    mt19937 rng(813);
    for (int h : {1, 3, 4, 5, 6, 17, 18, 19, 20, 23, 24, 25, 35, 36, 37, 38, 65}) {
        vector<vector<T>> extreme(h, vector<T>(h));
        for (int i = 0; i < h; ++i) {
            extreme[i][i] = 1;
            extreme.back()[i] = 1;
            extreme[i].back() = -1;
        }
        compare_reduction(extreme, rng);
        reverse(extreme.begin(), extreme.end());
        compare_reduction(extreme, rng);
        vector<vector<T>> band(h, vector<T>(h));
        for (int i = 0; i < h; ++i) {
            if (i) band[i][i - 1] = -1;
            if (i + 1 < h) band[i][i + 1] = 1;
        }
        shuffle(band.begin(), band.end(), rng);
        compare_reduction(band, rng);
        for (int w : {h / 2, h, 2 * h}) {
            vector<vector<T>> a(h, vector<T>(w));
            for (auto& row : a) {
                for (T& v : row) v = rng();
                if (w > h) row[0] = 0;
            }
            compare_reduction(a, rng);
            for (int j = 0; j < w; ++j) {
                for (int i = 0; i < h; ++i) if (j % 5 == 0 || rng() % 4) a[i][j] = 0;
            }
            if (h > 1) a.back() = a.front();
            compare_reduction(a, rng);
        }
    }
}

inline void self_check() {
    check_batches<modint<2>>();
    check_batches<modint<65537>>();
    check_batches<modint<998244353>>();
    check_batches<modint<2147483647>>();
    check_extended<modint<2147483647>>();
    check_extended<double>();
    const LinearSystemDecomposition<double> real({{0, 1}, {1, 2}, {2, 4}});
    auto solved = real.solve({1, 3, 6});
    assert(solved && *solved == vector<double>({1, 1}));
    assert(!real.solve({1, 3, 5}));
    for (int rows : {0, 2}) {
        vector<vector<mint>> a(rows);
        assert(gauss_jordan(a) == 0);
        assert(gauss_jordan(a, true) == 0);
    }
    check({{0, 0, 1}, {0, 0, 2}}, true);
    check({{0, 0, 0}, {0, 1, 2}, {0, 2, 1}}, false);
    mt19937 rng(163);
    for (int w : {511, 512, 513, 1025}) {
        using T = modint<998244353>;
        vector<vector<T>> a(38, vector<T>(w));
        for (int i = 0; i < 38; ++i)
            for (int j = 0; j < w; ++j)
                if (j % 3 && j < w - i % 4) a[i][j] = rng();
        compare_reduction(a, rng);
        for (auto& row : a) fill(row.begin(), row.begin() + 507, T(0));
        reverse(a.begin(), a.end());
        compare_reduction(a, rng);
    }
    for (int tc = 0; tc < 400; ++tc) {
        int h = 1 + rng() % 6, w = rng() % 8;
        vector<vector<mint>> a(h, vector<mint>(w));
        for (auto& row : a) for (auto& x : row) x = rng() % MOD;
        if (w && tc % 3 == 0) for (auto& row : a) row[0] = 0;
        check(a, false);
        check(a, true);
    }
}

int main() {
    self_check();
}
