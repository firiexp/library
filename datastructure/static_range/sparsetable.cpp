#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SPARSETABLE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SPARSETABLE_CPP

template <class F>
struct SparseTable {
    using T = typename F::T;

private:
    int n = 0;
    vector<T> table;

    static int top_bit(unsigned x) {
        return 31 - __builtin_clz(x);
    }
    size_t offset(int level) const {
        return size_t(level) * (size_t(n) + 1) - ((size_t(1) << level) - 1);
    }

public:
    SparseTable() = default;
    explicit SparseTable(const vector<T>& v) { build(v); }

    void build(const vector<T>& v) {
        n = v.size();
        int levels = n ? top_bit(n) + 1 : 0;
        table = vector<T>(offset(levels));
        copy(v.begin(), v.end(), table.begin());
        for (int k = 1; k < levels; ++k) {
            int half = 1 << (k - 1);
            size_t prev = offset(k - 1), row = offset(k);
            int length = n - 2 * half + 1;
            for (int j = 0; j < length; ++j) {
                table[row + j] = F::f(table[prev + j], table[prev + j + half]);
            }
        }
    }

    T query(int a, int b) const {
        int k = top_bit(b - a);
        size_t row = offset(k);
        return F::f(table[row + a], table[row + b - (1 << k)]);
    }
};

/**
 * @brief Sparse Table
 */

#endif
