#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/bitset/dynamic_bitset.cpp"
#include "../math/gf2/solve_linear_system_mod2.cpp"
#include "../datastructure/bitset/dynamic_bitset.cpp"
#include "../math/gf2/solve_linear_system_mod2.cpp"

inline int scalar_rank(const vector<DynamicBitset>& a, int m) {
    int n = (int)a.size(), rank = 0;
    vector<vector<int>> rows(n, vector<int>(m));
    for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) rows[i][j] = a[i].test(j);
    for (int col = 0; col < m && rank < n; ++col) {
        int pivot = rank;
        while (pivot < n && !rows[pivot][col]) ++pivot;
        if (pivot == n) continue;
        swap(rows[pivot], rows[rank]);
        for (int i = rank + 1; i < n; ++i) if (rows[i][col])
            for (int j = col; j < m; ++j) rows[i][j] ^= rows[rank][j];
        ++rank;
    }
    return rank;
}

inline bool satisfies(const vector<DynamicBitset>& a, const DynamicBitset& b, const DynamicBitset& x) {
    for (int i = 0; i < (int)a.size(); ++i) {
        bool value = false;
        for (int j = 0; j < x.size(); ++j) value ^= a[i].test(j) && x.test(j);
        if (value != b.test(i)) return false;
    }
    return true;
}

inline void check(const vector<DynamicBitset>& a, const DynamicBitset& b, int m) {
    auto original_a = a;
    auto original_b = b;
    auto solution = a.empty() ? solve_linear_system_mod2(a, b, m) : solve_linear_system_mod2(a, b);
    auto single = solve_linear_system_mod2(a, b, m, false);
    assert(bool(single) == bool(solution));
    if (single) {
        assert(single->rank == solution->rank);
        assert((single->particular ^ solution->particular).none());
        assert(single->basis.capacity() == 0);
    }
    for (int i = 0; i < (int)a.size(); ++i) assert((a[i] ^ original_a[i]).none());
    assert((b ^ original_b).none());
    int rank = scalar_rank(a, m);
    vector<DynamicBitset> augmented(a.size(), DynamicBitset(m + 1));
    for (int i = 0; i < (int)a.size(); ++i) {
        for (int j = 0; j < m; ++j) augmented[i].assign(j, a[i].test(j));
        augmented[i].assign(m, b.test(i));
    }
    assert(bool(solution) == (rank == scalar_rank(augmented, m + 1)));
    if (solution) {
        assert(solution->rank == rank && solution->particular.size() == m);
        assert((int)solution->basis.size() == m - rank);
        assert(satisfies(a, b, solution->particular));
        for (const auto& v : solution->basis) {
            assert(v.size() == m);
            assert(satisfies(a, DynamicBitset((int)a.size()), v));
        }
        assert(scalar_rank(solution->basis, m) == m - rank);
    }
    if (m > 8) return;
    vector<bool> generated(1 << m);
    if (solution) {
        for (int mask = 0; mask < (1 << (m - rank)); ++mask) {
            auto x = solution->particular;
            for (int j = 0; j < m - rank; ++j) if (mask >> j & 1) x ^= solution->basis[j];
            int code = 0;
            for (int j = 0; j < m; ++j) if (x.test(j)) code |= 1 << j;
            assert(!generated[code]);
            generated[code] = true;
        }
    }
    for (int mask = 0; mask < (1 << m); ++mask) {
        DynamicBitset x(m);
        for (int j = 0; j < m; ++j) x.assign(j, mask >> j & 1);
        assert(generated[mask] == satisfies(a, b, x));
    }
}

inline void check_basis(int n, int rank, int free_count, mt19937 &rng) {
    int m = rank + free_count;
    vector<int> pivot, other;
    for (int j = 0; j < m; ++j) {
        if (int(pivot.size()) == rank || (j >= rank / 2 && j % 3 == 1 && int(other.size()) < free_count))
            other.push_back(j);
        else pivot.push_back(j);
    }
    vector<DynamicBitset> a(n, DynamicBitset(m)), basis(free_count, DynamicBitset(m));
    DynamicBitset b(n), answer(m);
    for (int i = 0; i < free_count; ++i) basis[i].set(other[i]);
    for (int i = 0; i < rank; ++i) {
        a[i].set(pivot[i]);
        if (rng() & 1) {
            b.set(i);
            answer.set(pivot[i]);
        }
        for (int j = 0; j < free_count; ++j) if (other[j] > pivot[i] && (rng() & 1)) {
            a[i].set(other[j]);
            basis[j].set(pivot[i]);
        }
    }
    for (int it = 0; it < 4 * n; ++it) {
        int i = rng() % n, j = rng() % n;
        if (i == j) continue;
        a[i] ^= a[j];
        if (b.test(j)) b.flip(i);
        swap(a[i], a[j]);
        if (b.test(i) != b.test(j)) {
            b.flip(i);
            b.flip(j);
        }
    }
    auto solution = solve_linear_system_mod2(a, b);
    assert(solution && solution->rank == rank && int(solution->basis.size()) == free_count);
    assert((solution->particular ^ answer).none());
    for (int i = 0; i < free_count; ++i) assert((solution->basis[i] ^ basis[i]).none());
    auto single = solve_linear_system_mod2(a, b, -1, false);
    assert(single && single->rank == rank && single->basis.empty() && (single->particular ^ answer).none());
}

int main() {
    auto empty = solve_linear_system_mod2({}, {});
    assert(empty && empty->rank == 0 && empty->particular.empty() && empty->basis.empty());
    const int width = 200000;
    for (int n : {0, 2}) {
        vector<DynamicBitset> a(n, DynamicBitset(width));
        DynamicBitset b(n, true);
        if (n) {
            a[0].set(width - 1);
            a[1].set(width - 1);
        }
        auto single = solve_linear_system_mod2(a, b, width, false);
        assert(single && single->rank == (n != 0));
        assert(single->particular.size() == width && single->basis.capacity() == 0);
        for (int j = 0; j < width; ++j) assert(single->particular.test(j) == (n && j == width - 1));
        assert(satisfies(a, b, single->particular));
        if (n) {
            b.flip(1);
            assert(!solve_linear_system_mod2(a, b, width, false));
        }
    }
    for (int n = 0; n <= 3; ++n) for (int m = 0; m <= 3; ++m) {
        for (int mask = 0; mask < (1 << (n * (m + 1))); ++mask) {
            int bits = mask;
            vector<DynamicBitset> a(n, DynamicBitset(m));
            DynamicBitset b(n);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < m; ++j, bits >>= 1) a[i].assign(j, bits & 1);
                b.assign(i, bits & 1);
                bits >>= 1;
            }
            check(a, b, m);
        }
    }
    mt19937 rng(132);
    for (int n : {63, 64, 511, 512, 1023, 1024, 1025, 2048}) {
        for (int f : {0, 1, 31, 32, 33, 64, 65, 257}) check_basis(n, min(n, 513), f, rng);
    }
    for (int m : {0, 1, 7, 8, 63, 64, 65, 127, 128, 129}) {
        check({}, {}, m);
        for (int tc = 0; tc < 30; ++tc) {
            int n = rng() % 20;
            vector<DynamicBitset> a(n, DynamicBitset(m));
            DynamicBitset b(n);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < m; ++j) a[i].assign(j, rng() % 2);
                b.assign(i, rng() % 2);
            }
            check(a, b, m);
        }
    }
    vector<DynamicBitset> a(65, DynamicBitset(129));
    DynamicBitset b(65);
    for (int i = 0; i < 64; ++i) {
        a[i].set(128 - i);
        b.assign(i, i % 2);
    }
    a[64] = a[0];
    check(a, b, 129);
    b.flip(64);
    check(a, b, 129);
    auto moved = solve_linear_system_mod2(std::move(a), std::move(b));
    assert(!moved);

    const vector<int> pivots = {63, 64, 65, 127, 128, 129, 511, 512, 513};
    int count = (int)pivots.size();
    vector<DynamicBitset> rows(count + 1, DynamicBitset(577));
    DynamicBitset rhs(count + 1);
    for (int i = 0; i < count; ++i) {
        for (int j = i; j < count; ++j) rows[i].set(pivots[j]);
        rows[i].set(576);
        rhs.assign(i, i % 2);
    }
    rows.back() = rows.front();
    check(rows, rhs, 577);
    rhs.flip(count);
    check(rows, rhs, 577);

    for (auto [height, width] : vector<pair<int, int>>{
             {255, 65}, {256, 7}, {256, 8}, {257, 9},
             {256, 31}, {256, 32}, {257, 33}, {256, 63}, {256, 64},
             {257, 65}, {300, 127}, {512, 128}, {513, 129}, {256, 337}}) {
        vector<DynamicBitset> a(height, DynamicBitset(width));
        DynamicBitset b(height);
        for (int i = 0; i + 1 < height; ++i) {
            for (int j = 0; j < width; ++j) {
                if ((j >= 8 && j < 24) || j % 8 == 5) continue;
                if (rng() & 1) a[i].set(j);
            }
            b.assign(i, a[i].test(0) ^ a[i].test(width - 1));
        }
        a.back() = a.front();
        b.assign(height - 1, b.test(0));
        check(a, b, width);
        b.flip(height - 1);
        check(a, b, width);
    }
    vector<DynamicBitset> zero(256, DynamicBitset(65));
    check(zero, DynamicBitset(256), 65);
    check(zero, DynamicBitset(256, true), 65);
}
