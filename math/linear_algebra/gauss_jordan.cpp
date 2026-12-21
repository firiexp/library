#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_CPP

namespace elimination_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class T>
void subtract(vector<T>& dst, const T* src, T factor, int first, int last) {
    if (first == last || factor == T(0)) return;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod == 2) {
        for (int j = first; j < last; ++j) dst[j].value() ^= src[j].value();
    } else if constexpr (mod > 2) {
        unsigned long long neg = mod - factor.value();
        for (int j = first; j < last; ++j)
            dst[j].value() = (dst[j].value() + neg * src[j].value()) % mod;
    } else {
        for (int j = first; j < last; ++j) dst[j] -= src[j] * factor;
    }
}

enum class Form { rank, determinant, inverse, reduced };

template<Form form, class T>
class Elimination {
    static constexpr bool forward_only = form == Form::rank || form == Form::determinant;
    static constexpr bool inverse = form == Form::inverse;
    using Wide = unsigned long long;
    static constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    static constexpr Wide bound = mod - 1;
    static constexpr Wide batch = mod > 2 ? (~0ULL - bound) / (bound * bound) : 1;
    struct Pivot {
        int col, left, right, next_row;
        const T *row;
        T *factors;
        T inv;
        unsigned neg = 0;
    };
    vector<vector<T>>& a;
    int h, w, rank = 0;
    vector<Pivot> panel;
    vector<Wide> buffer;
    static constexpr int page_words = 4096 / sizeof(Wide);

    void apply_tail(vector<T>& row, int first, int left, int right) {
        while (left < right) {
            int n = min(right - left, (int)buffer.size());
            for (int j = 0; j < n; ++j) buffer[j] = row[left + j].value();
            for (int k = first; k < (int)panel.size(); ++k) {
                const auto &p = panel[k];
                if (!p.neg) continue;
                int end = min(n, p.right - left);
                for (int j = 0; j < end; ++j) buffer[j] += Wide(p.neg) * p.row[left + j].value();
            }
            for (int j = 0; j < n; ++j) row[left + j].value() = buffer[j] % mod;
            left += n;
        }
    }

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
                if (p.factors) p.factors[i] = x;
                return x;
            }
        };
        T factor = coefficient(*start, row[start->col]);
        if constexpr (inverse) row[start->col] = T(0);
        int l = start->left, r = start->right;
        if constexpr (mod > 2) {
            int max_col = start->col;
            for (auto it = start + 1; it != panel.end(); ++it) max_col = max(max_col, it->col);
            int stop = min(w, max(page_words, max_col + 1));
            int last = r;
            r = min(stop, r);
            start->neg = mod - factor.value();
            bool combined = false;
            for (auto it = start + 1; it != panel.end(); ++it) {
                auto &p = *it;
                int j = p.col;
                T x = row[j];
                if (l <= j && j < r) {
                    Wide v = combined ? buffer[j] : x.value() + Wide(start->neg) * start->row[j].value();
                    x.value() = v % mod;
                }
                if (x == T(0)) {
                    p.neg = 0;
                    continue;
                }
                if (!combined) {
                    if ((int)buffer.size() < stop) buffer.resize(stop);
                    Wide neg = start->neg;
                    for (int t = l; t < r; ++t) buffer[t] = row[t].value() + neg * start->row[t].value();
                    combined = true;
                }
                while (p.left < l) {
                    --l;
                    buffer[l] = row[l].value();
                }
                last = max(last, p.right);
                int end = min(stop, p.right);
                while (r < end) {
                    buffer[r] = row[r].value();
                    ++r;
                }
                if constexpr (inverse) buffer[j] = 0;
                p.neg = mod - coefficient(p, x).value();
                for (int t = p.left; t < end; ++t) buffer[t] += Wide(p.neg) * p.row[t].value();
            }
            if (combined) {
                for (int j = l; j < r; ++j) row[j].value() = buffer[j] % mod;
                apply_tail(row, start - panel.begin(), max(stop, l), last);
                return;
            }
            r = last;
        }
        subtract(row, start->row, factor, l, r);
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
            T *factors = nullptr;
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
                        for (int i = 0; i + 1 < rank; ++i) factors[i] = a[i][col];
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
int forward_eliminate(vector<vector<T>>& a, T* det) {
    int w = a.empty() ? 0 : a[0].size();
    return Elimination<Determinant ? Form::determinant : Form::rank, T>(a).run(w, det, nullptr);
}

template<bool Inverse = false, class T, class Record>
int reduce(vector<vector<T>>& a, int columns, Record record, vector<int>* pivots = nullptr) {
    return Elimination<Inverse ? Form::inverse : Form::reduced, T>(a).run(columns, nullptr, record, pivots);
}

template<class T>
int reduce(vector<vector<T>>& a, int columns, vector<int>& pivots) {
    return reduce(a, columns, [](int, int, T) -> T* { return nullptr; }, &pivots);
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
    vector<int> pivots;
    return elimination_detail::reduce(a, w - (is_extended && w), pivots);
}

#endif

/**
 * @brief 体上の掃き出し法(Gauss-Jordan法)
 */
