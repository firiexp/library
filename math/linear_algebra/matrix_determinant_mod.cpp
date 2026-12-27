#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_MOD_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_MOD_CPP

inline ll matrix_determinant_mod(vector<vector<ll>> A, int mod) {
    assert(mod >= 1);
    int n = A.size();
    for (auto& row : A) {
        assert((int)row.size() == n);
        for (auto& x : row) {
            if (0 <= x && x < mod) continue;
            x %= mod;
            if (x < 0) x += mod;
        }
    }
    const auto reciprocal = ~0ULL / mod;
    auto reduce = [&](ll x) {
        ll q = (__uint128_t)x * reciprocal >> 64;
        ll r = x - q * mod;
        return r >= mod ? r - mod : r;
    };
    ll det = 1 % mod;
    for (int col = 0; col < n; ++col) {
        auto& pivot = A[col];
        for (int row = col + 1; row < n; ++row) {
            auto& target = A[row];
            while (target[col]) {
                if (!pivot[col] || pivot[col] > target[col]) {
                    swap(pivot, target);
                    det = -det;
                    if (!target[col]) break;
                }
                ll quotient = target[col] / pivot[col];
                target[col] -= quotient * pivot[col];
                for (int j = col + 1; j < n; ++j)
                    target[j] = reduce(target[j] + (mod - quotient) * pivot[j]);
            }
        }
        if (!pivot[col]) return 0;
        det = det * pivot[col] % mod;
    }
    if (det < 0) det += mod;
    return det;
}

template<class Mint>
Mint matrix_determinant_mod(const vector<vector<Mint>>& A) {
    auto mod = Mint::get_mod();
    assert(1 <= mod && mod <= INT_MAX);
    int n = A.size();
    vector<vector<ll>> values(n, vector<ll>(n));
    for (int i = 0; i < n; ++i) {
        assert((int)A[i].size() == n);
        for (int j = 0; j < n; ++j) values[i][j] = A[i][j].value();
    }
    return Mint(matrix_determinant_mod(move(values), (int)mod));
}

#endif

/**
 * @brief 任意 mod の行列式
 */
