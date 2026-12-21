#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP

#include "disjoint_sparse_table.cpp"

template<class V>
class StaticRangeMinimum {
    using Word = unsigned;
    static constexpr int bits = numeric_limits<Word>::digits;
    static constexpr int group = 8;
    static constexpr int stride = group * bits / 2;
    struct Minimum {
        using T = V;
        static V e() { return V(); }
        static V f(V x, V y) { return min(x, y); }
    };
    vector<V> values;
    shared_ptr<V[]> pieces, window;
    vector<Word> mask;
    DisjointSparseTable<Minimum> blocks;

    V edges(int l, int r) const {
        return min(pieces[l], pieces[r - group - 1]);
    }

    V within(int b, int e) const {
        Word active = ((mask[e / 2] << (e & 1)) | 1u) << (bits - (e - b));
        int first = b + (bits - 1 - static_range_detail::top_bit(active));
        V x = pieces[group * first];
        return min(x, pieces[group * (e - 1)]);
    }

public:
    StaticRangeMinimum() = default;
    explicit StaticRangeMinimum(vector<V> a) { build(std::move(a)); }

    void build(vector<V> a) {
        values = std::move(a);
        const auto& v = values;
        int n = v.size(), count = (n - 1) / group;
        int m = max(0, n - group);
        pieces.reset(new V[m]);
        for (int i = 0; i < m; i += group) {
            V x = v[i + group];
            int end = min(group, m - i);
            for (int j = group - 1; j >= 0; --j) {
                x = min(x, v[i + j]);
                if (j < end) pieces[i + j] = x;
            }
            x = v[i + group];
            for (int j = 1; j < end; ++j) {
                x = min(x, v[i + group + j]);
                pieces[i + j] = min(x, pieces[i + j]);
            }
        }

        mask.resize(count / 2 + 1);
        Word stack = 0;
        for (int j = 1; j < count; j += 2) {
            stack <<= 2;
            V x = pieces[(j - 1) * group], y = pieces[j * group];
            V low = min(x, y);
            while (stack) {
                int top = j - static_range_detail::top_bit(stack & -stack);
                if (!(low < pieces[top * group])) break;
                stack &= stack - 1;
            }
            stack |= x < y ? 3u : 1u;
            mask[(j + 1) / 2] = stack;
        }

        window.reset(new V[max(0, n - stride)]);
        for (int i = 0; i < n - stride; i += group) {
            V mid = within(i / group + 1, (i + stride) / group);
            int end = min(i + group, n - stride);
            for (int l = i; l < end; ++l) window[l] = min(mid, edges(l, l + stride + 1));
        }
        vector<V> minima;
        minima.reserve(n / stride);
        for (int i = 0; i < n - stride; i += stride) minima.push_back(window[i]);
        blocks.build(minima);
    }

    V operator[](int i) const { return values[i]; }

    V query(int l, int r) const {
        assert(0 <= l && l < r && r <= (int)values.size());
        if (r - l <= group) {
            V best = min(values[l], values[r - 1]);
            for (int i = l + 1; i < r - 1; ++i) best = min(best, values[i]);
            return best;
        }
        if (r - l <= 2 * (group + 1)) return edges(l, r);
        if (r - l < 2 * stride) {
            V ends = edges(l, r);
            return min(ends, within((unsigned(l) + group - 1) / group, unsigned(r - 1) / group));
        }
        V outer = min(window[l], window[r - stride - 1]);
        V mid = blocks.query((unsigned(l) + stride - 1) / stride, unsigned(r - 1) / stride);
        return min(outer, mid);
    }
};

#endif

/**
 * @brief 静的区間最小値(Static RMQ)
 */
