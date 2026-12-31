#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP

#include "../../util/internal/simd.cpp"

namespace elimination_detail {
using Wide = unsigned long long;

#if FIRIEXP_HAS_X86_SIMD
template<class T>
__attribute__((target("avx2"))) inline void add_row(Wide *dst, const T *src, unsigned f, int n) {
    using V = Wide __attribute__((vector_size(32)));
    using I = int __attribute__((vector_size(32)));
    V scale{f, f, f, f};
    int i = 0;
#pragma GCC unroll 4
    for (; n - i >= 4; i += 4) {
        V x, v{src[i].value(), src[i + 1].value(), src[i + 2].value(), src[i + 3].value()};
        __builtin_memcpy(&x, dst + i, sizeof(x));
        x += (V)__builtin_ia32_pmuludq256((I)v, (I)scale);
        __builtin_memcpy(dst + i, &x, sizeof(x));
    }
    for (; i < n; ++i) dst[i] += Wide(f) * src[i].value();
}
#endif

template<class T>
inline void add(Wide *dst, const T *src, unsigned f, int n) {
#if FIRIEXP_HAS_X86_SIMD
    if (n >= 24 && FIRIEXP_SIMD_HAS_AVX2()) return add_row(dst, src, f, n);
#endif
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 4
#endif
    for (int i = 0; i < n; ++i) dst[i] += Wide(f) * src[i].value();
}

template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class T>
inline constexpr unsigned canonical_mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));

template<class T>
inline void subtract(T *dst, const T *src, T factor, int n) {
    if (n == 0 || factor == T(0)) return;
    constexpr unsigned mod = canonical_mod<T>;
    if constexpr (mod == 2) {
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 8
#endif
        for (int j = 0; j < n; ++j) dst[j].value() ^= src[j].value();
    } else if constexpr (mod > 2) {
        Wide neg = mod - factor.value();
        for (int j = 0; j < n; ++j)
            dst[j].value() = (dst[j].value() + neg * src[j].value()) % mod;
    } else {
        for (int j = 0; j < n; ++j) dst[j] -= src[j] * factor;
    }
}

inline constexpr Wide batch_size(Wide mod) {
    Wide bound = mod - 1;
    return mod > 2 ? (~0ULL - bound) / (bound * bound) : 1;
}

template<class T>
struct Factors {
    int first = 0;
    vector<T> values;

    int end() const { return first + (int)values.size(); }
    void append(int i, T x, int rows) {
#ifdef LOCAL
        assert(end() <= i && i < rows);
#endif
        if (values.empty()) first = i;
        int n = i - first;
        if (n >= (int)values.capacity()) values.reserve(n + min(n + 1, rows - i));
        if (i != end()) values.resize(n, T(0));
        values.push_back(x);
    }
};

enum class Form { rank, determinant, inverse, reduced };

template<Form form, class T>
class Elimination {
    inline static constexpr bool forward_only = form == Form::rank || form == Form::determinant;
    inline static constexpr bool inverse = form == Form::inverse;
    inline static constexpr unsigned mod = canonical_mod<T>;
    inline static constexpr Wide batch = batch_size(mod);
    struct Pivot {
        int col, left, right, next_row;
        const T *row;
        Factors<T> *factors;
        T inv;
    };
    vector<vector<T>>& a;
    int h, w, rank = 0;
    vector<Pivot> panel;
    vector<Wide> buffer;

    void apply(int i, int first) {
        auto &row = a[i];
        auto start = find_if(panel.begin() + first, panel.end(), [&](const Pivot& p) {
            return !(row[p.col] == T(0));
        });
        if (start == panel.end()) return;
        auto coefficient = [&](Pivot& p, T x) {
            if constexpr (forward_only) {
                if (p.inv == T(0)) p.inv = T(1) / p.row[p.col];
                return x * p.inv;
            } else {
                if (p.factors) p.factors->append(i, x, h);
                return x;
            }
        };
        if constexpr (mod > 2) {
            if (start + 1 != panel.end()) {
                if (buffer.empty()) buffer.resize(w);
                int l = start->left, r = l;
                for (auto it = start; it != panel.end(); ++it) {
                    int j = it->col;
                    T x = row[j];
                    if (l <= j && j < r) x.value() = buffer[j] % mod;
                    if (x == T(0)) continue;
                    for (int k = it->left; k < l; ++k) buffer[k] = row[k].value();
                    for (int k = r; k < it->right; ++k) buffer[k] = row[k].value();
                    l = min(l, it->left);
                    r = max(r, it->right);
                    if constexpr (inverse) buffer[j] = 0;
                    unsigned f = mod - coefficient(*it, x).value();
                    add(buffer.data() + it->left, it->row + it->left, f, it->right - it->left);
                }
                for (int j = l; j < r; ++j) row[j].value() = buffer[j] % mod;
                return;
            }
        }
        T factor = coefficient(*start, row[start->col]);
        if constexpr (inverse) row[start->col] = T(0);
        int l = start->left;
        subtract(row.data() + l, start->row + l, factor, start->right - l);
    }

    static int end_col(const vector<T>& row, int first, int skip = 0) {
        auto nonzero = [](const T& x) { return !(x == T(0)); };
        return find_if(row.rbegin() + skip, row.rend() - first, nonzero).base() - row.begin();
    }

    void advance(int i, int &first) {
        while (first && panel[first - 1].next_row <= i) --first;
        if (first < (int)panel.size()) apply(i, first);
    }

    int select_pivot(int col) {
        int pivot = rank, first = panel.size();
        int ready = panel.empty() ? h : panel.back().next_row;
        while (pivot < ready && a[pivot][col] == T(0)) ++pivot;
        if (ready < h && pivot == ready) {
            while (pivot < h) {
                advance(pivot, first);
                if (!(a[pivot][col] == T(0))) break;
                ++pivot;
            }
            panel.back().next_row = pivot == h ? h : pivot + 1;
        }
        return pivot;
    }

    void flush() {
        int first = panel.size();
        for (int i = rank; i < h; ++i) advance(i, first);
        if constexpr (inverse) {
            int base = rank - (int)panel.size();
            for (int i = 0; i + 1 < rank; ++i) apply(i, max(0, i + 1 - base));
        }
        panel.clear();
    }

    void back_substitute(const vector<int>& pivots, int width) {
        vector<int> holes;
        int kept = 0;
        for (int j = 0; j < rank; ++j) {
            if (pivots[kept] == j) ++kept;
            else holes.push_back(j);
        }
        auto swap_columns = [&]() {
            for (int i = 0; i < rank; ++i)
                for (int j = max(i, kept); j < rank; ++j) swap(a[i][holes[j - kept]], a[i][pivots[j]]);
        };
        swap_columns();
        for (int i = rank - 1; i >= 0; --i) {
            if (!panel.empty()) apply(i, 0);
            int col = i < kept ? pivots[i] : holes[i - kept];
            for (int j = 0; j < rank; ++j) a[i][j] = T(0);
            a[i][col] = T(1);
            int right = end_col(a[i], rank, w - width);
            if (right == rank) continue;
            panel.push_back({col, rank, right, 0, a[i].data(), nullptr, T(0)});
            if (panel.size() == batch) {
                for (int j = 0; j < i; ++j) apply(j, 0);
                panel.clear();
            }
        }
        swap_columns();
    }

public:
    explicit Elimination(vector<vector<T>>& a) : a(a), h(a.size()), w(h ? a[0].size() : 0) {}

    template<class Record>
    int run(int columns, T* det, Record record, vector<int>* pivots = nullptr) {
#ifdef LOCAL
        assert(0 <= columns && (!h || columns <= w));
        for ([[maybe_unused]] const auto &row : a) assert((int)row.size() == w);
#endif
        int limit = min(h, columns), width = 0;
        if (pivots) pivots->reserve(limit);
        if (forward_only && limit) --limit;
        panel.reserve(min<Wide>(batch, limit));
        for (int col = 0; col < columns && rank < h; ++col) {
            int pivot = select_pivot(col);
            if (pivot == h) {
                if constexpr (inverse || form == Form::determinant) return rank;
                panel.clear();
                continue;
            }
            if (pivot != rank) swap(a[pivot], a[rank]);
            auto &row = a[rank];
            if constexpr (form == Form::determinant) {
                if (pivot != rank) *det = -*det;
                *det *= row[col];
            }
            ++rank;
            if (forward_only && rank == h) break;
            int left = inverse ? 0 : col + int(forward_only);
            while (left < col && row[left] == T(0)) ++left;
            int right = end_col(row, col + 1);
            if (left == right) continue;
            Factors<T> *factors = nullptr;
            if constexpr (!forward_only) {
                T inv = T(1) / row[col];
                factors = record(pivot, col, inv);
                if constexpr (inverse) {
                    row[col] = T(1);
                } else {
                    if (pivots) {
                        pivots->push_back(col);
                        width = max(width, right);
                    }
                    if (factors) {
                        for (int i = 0; i + 1 < rank; ++i)
                            if (!(a[i][col] == T(0))) factors->append(i, a[i][col], h);
                    }
                }
                for (int j = left; j < right; ++j) row[j] *= inv;
            }
            panel.push_back({col, left, right, rank, row.data(), factors, T(0)});
            if (panel.size() == batch) flush();
        }
        if (!forward_only && !panel.empty()) flush();
        if constexpr (form == Form::reduced) {
            if (pivots) back_substitute(*pivots, width);
        }
        return rank;
    }
};

template<bool Determinant, class T>
inline int forward_eliminate(vector<vector<T>>& a, T* det) {
    int w = a.empty() ? 0 : a[0].size();
    return Elimination<Determinant ? Form::determinant : Form::rank, T>(a).run(w, det, nullptr);
}

template<bool Inverse = false, class T, class Record>
inline int reduce(vector<vector<T>>& a, int columns, Record record, vector<int>* pivots = nullptr) {
    return Elimination<Inverse ? Form::inverse : Form::reduced, T>(a).run(columns, nullptr, record, pivots);
}

template<class T>
inline int reduce(vector<vector<T>>& a, int columns, vector<int>& pivots) {
    return reduce(a, columns, [](int, int, T) { return nullptr; }, &pivots);
}

template<class T>
inline vector<vector<T>> kernel_basis(const vector<vector<T>>& a, int columns, const vector<int>& pivots) {
    vector<char> used(columns);
    for (int col : pivots) used[col] = true;
    vector<vector<T>> basis;
    for (int col = 0; col < columns; ++col) {
        if (used[col]) continue;
        vector<T> v(columns, T(0));
        v[col] = T(1);
        for (int i = 0; i < (int)pivots.size(); ++i) v[pivots[i]] = -a[i][col];
        basis.push_back(std::move(v));
    }
    return basis;
}
}

template<class T>
inline int gauss_jordan(vector<vector<T>>& a, bool is_extended = false) {
    int w = a.empty() ? 0 : a[0].size();
    vector<int> pivots;
    return elimination_detail::reduce(a, w - (is_extended && w), pivots);
}

#endif

/**
 * @brief 体上の掃き出し法(Gauss-Jordan法)
 */
