#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SPARSETABLE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SPARSETABLE_CPP

template <class F>
struct SparseTable {
    using T = typename F::T;

private:
    int n = 0, shift = 0, blocks = 0;
    unique_ptr<T[]> table;
    size_t used = 0, cap = 0, edge = 0, base = 0;

    static int top_bit(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_clz(1u) - __builtin_clz(x);
#else
        int k = 0;
        while (x >>= 1) ++k;
        return k;
#endif
    }

    static size_t offset(int width, int level) {
        return size_t(level) * (size_t(width) + 1) - ((size_t(1) << level) - 1);
    }

    static void build_table(T *p, int width, int levels) {
        for (int k = 1; k < levels; ++k) {
            int half = 1 << (k - 1);
            auto prev = p + offset(width, k - 1), row = p + offset(width, k);
            for (int j = 0; j <= width - 2 * half; ++j) row[j] = F::f(prev[j], prev[j + half]);
        }
    }

public:
    SparseTable() = default;
    explicit SparseTable(const vector<T>& v) { build(v); }
    SparseTable(const SparseTable& o)
        : n(o.n), shift(o.shift), blocks(o.blocks), used(o.used), cap(o.used), edge(o.edge), base(o.base) {
        if (used) {
            table.reset(new T[used]);
            copy_n(o.table.get(), used, table.get());
        }
    }
    SparseTable(SparseTable&&) noexcept = default;
    SparseTable& operator=(const SparseTable& o) {
        if (this == &o) return *this;
        SparseTable tmp(o);
        *this = std::move(tmp);
        return *this;
    }
    SparseTable& operator=(SparseTable&&) noexcept = default;

    void build(const vector<T>& v) {
        assert(v.size() <= size_t(numeric_limits<int>::max()));
        n = v.size();
        if (!n) {
            table.reset();
            used = cap = 0;
            return;
        }
        int k = top_bit(n);
        shift = n <= 16384 ? k : top_bit(k);
        blocks = n >> shift;
        edge = offset(n, shift);
        base = offset(n, shift + 1);
        int levels = top_bit(blocks) + 1;
        size_t need = base + (levels > 1 ? offset(blocks, levels) : 0);
        if (need > cap) {
            table.reset();
            table.reset(new T[need]);
            cap = need;
        }
        used = need;
        copy(v.begin(), v.end(), table.get());
        build_table(table.get(), n, shift + 1);
        if (levels == 1) return;
        for (int i = 0; i < blocks; ++i) table[base + i] = table[edge + (i << shift)];
        build_table(table.get() + base, blocks, levels);
    }

    T query(int l, int r) const {
        assert(0 <= l && l < r && r <= n);
        int k = top_bit(r - l);
        if (k <= shift) {
            auto row = table.get() + offset(n, k);
            return F::f(row[l], row[r - (1 << k)]);
        }
        int width = 1 << shift;
        int a = (unsigned(l) + width - 1) >> shift, b = r >> shift;
        int d = top_bit(b - a);
        auto row = table.get() + base + offset(blocks, d);
        auto mid = F::f(row[a], row[b - (1 << d)]);
        return F::f(F::f(table[edge + l], mid), table[edge + r - width]);
    }
};

/**
 * @brief Sparse Table
 */

#endif
