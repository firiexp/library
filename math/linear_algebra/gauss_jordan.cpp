#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP

namespace elimination_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class T>
void subtract(vector<T>& dst, const vector<T>& src, T factor, int first, int last) {
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod) {
        unsigned long long neg = mod - factor.value();
        for (int j = first; j < last; ++j)
            dst[j].value() = (dst[j].value() + neg * src[j].value()) % mod;
    } else {
        for (int j = first; j < last; ++j) dst[j] -= src[j] * factor;
    }
}

template<class T>
int select_pivot(vector<vector<T>>& a, int row, int col) {
    int pivot = row;
    while (pivot < (int)a.size() && a[pivot][col] == T(0)) ++pivot;
    if (pivot < (int)a.size() && pivot != row) swap(a[pivot], a[row]);
    return pivot;
}

template<bool Determinant, class T>
int forward_eliminate(vector<vector<T>>& a, T* det) {
    int h = a.size(), w = h ? a[0].size() : 0;
    int rank = 0;
    for (int col = 0; col < w && rank < h; ++col) {
        int pivot = select_pivot(a, rank, col);
        if (pivot == h) {
            if constexpr (Determinant) break;
            continue;
        }
        if constexpr (Determinant) {
            if (pivot != rank) *det = -*det;
            *det *= a[rank][col];
        }
        int first = rank + 1;
        while (first < h && a[first][col] == T(0)) ++first;
        if (first == h) {
            ++rank;
            continue;
        }
        T inv = T(1) / a[rank][col];
        int last = w;
        while (last > col + 1 && a[rank][last - 1] == T(0)) --last;
        for (int i = first; i < h; ++i) {
            if (a[i][col] == T(0)) continue;
            T factor = a[i][col] * inv;
            subtract(a[i], a[rank], factor, col + 1, last);
        }
        ++rank;
    }
    return rank;
}

template<bool Inverse = false, class T, class Record>
int reduce(vector<vector<T>>& a, int columns, Record record) {
    int h = a.size(), w = h ? a[0].size() : 0;
    int rank = 0;
    for (int col = 0; col < columns && rank < h; ++col) {
        int pivot = select_pivot(a, rank, col);
        if (pivot == h) {
            if constexpr (Inverse) break;
            continue;
        }
        T inv = T(1) / a[rank][col];
        T* factors = record(pivot, col, inv);
        if constexpr (Inverse) a[rank][col] = T(1);
        int first = Inverse ? 0 : col;
        while (first < col && a[rank][first] == T(0)) ++first;
        int last = w;
        while (last > col + 1 && a[rank][last - 1] == T(0)) --last;
        for (int j = first; j < last; ++j) a[rank][j] *= inv;
        for (int i = 0; i < h; ++i) {
            if (i == rank || a[i][col] == T(0)) continue;
            T factor = a[i][col];
            if (factors) factors[i] = factor;
            if constexpr (Inverse) a[i][col] = T(0);
            subtract(a[i], a[rank], factor, first, last);
        }
        ++rank;
    }
    return rank;
}

template<class T>
vector<vector<T>> kernel_basis(const vector<vector<T>>& a, int columns, const vector<int>& pivots) {
    vector<char> used(columns);
    for (int col : pivots) used[col] = true;
    vector<vector<T>> basis;
    for (int col = 0; col < columns; ++col) {
        if (used[col]) continue;
        vector<T> v(columns, T(0));
        v[col] = T(1);
        for (int i = 0; i < (int)pivots.size(); ++i) v[pivots[i]] = -a[i][col];
        basis.push_back(move(v));
    }
    return basis;
}
}

template<class T>
int gauss_jordan(vector<vector<T>>& a, bool is_extended = false) {
    int w = a.empty() ? 0 : a[0].size();
    return elimination_detail::reduce(a, w - (is_extended && w), [](int, int, T) -> T* {
        return nullptr;
    });
}

#endif

/**
 * @brief 体上の掃き出し法(Gauss-Jordan法)
 */
