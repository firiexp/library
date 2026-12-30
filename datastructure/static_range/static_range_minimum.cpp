#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_STATIC_RANGE_MINIMUM_CPP

#include "../internal/disjoint_table.cpp"

template<class V>
class StaticRangeMinimum {
    using Word = unsigned;
    inline static constexpr int bits = numeric_limits<Word>::digits;
    inline static constexpr int group = 8;
    inline static constexpr int stride = group * bits / 2;
    vector<V> values;
    shared_ptr<V[]> pieces, window;
    vector<Word> mask;
    vector<vector<V>> blocks;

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
        assert(a.size() <= size_t(numeric_limits<int>::max()));
        values = std::move(a);
        const auto& v = values;
        int n = v.size(), count = (n - 1) / group;
        int m = max(0, n - group);
        int len = max(0, n - stride);
        pieces.reset(new V[m]);
        window.reset(new V[len]);
        if (m >= 2) {
            auto two = [&](int i) { return min(v[i], v[i + 1]); };
            V x = two(3), y = two(5), left = min(two(1), x), mid = min(x, y);
            for (int i = 0; i < m - 1; i += 2) {
                V z = two(i + 7), right = min(y, z), body = min(left, right);
                pieces[i] = min(v[i], body);
                pieces[i + 1] = min(body, v[i + 9]);
                left = mid;
                mid = right;
                y = z;
            }
        }
        if (m & 1) pieces[m - 1] = *min_element(v.end() - 9, v.end());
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

        for (int i = 0; i < n - stride; i += group) {
            V mid = within(i / group + 1, (i + stride) / group);
            int end = min(i + group, n - stride);
            for (int l = i; l < end; ++l) window[l] = min(mid, edges(l, l + stride + 1));
        }
        int cols = (n - 1) / stride;
        int height = cols > 1 ? static_range_detail::top_bit(cols - 1) + 1 : cols;
        blocks.resize(height);
        if (!height) return;
        auto &base = blocks[0];
        base.resize(cols);
        for (int i = 0; i < cols; ++i) base[i] = window[i * stride];
        static_range_detail::build_rows(blocks, 0, height, [](const V &x, const V &y) { return min(x, y); });
    }

    V operator[](int i) const { return values[i]; }

    V query(int l, int r) const {
        assert(0 <= l && l < r && r <= (int)values.size());
        if (r - l >= 2 * stride) {
            V outer = min(window[l], window[r - stride - 1]);
            int a = (unsigned(l) + stride - 1) / stride, b = (r - 1) / stride - 1;
            const auto &row = blocks[static_range_detail::top_bit((a ^ b) | 1u)];
            return min(outer, min(row[a], row[b]));
        }
        if (r - l <= group) {
            if constexpr (is_integral_v<V>) {
                int half = (r - l - 1) >> 1, d = half >> 1;
                auto four = [&](int i) {
                    return min(min(values[i], values[i + half]), min(values[i + d], values[i + half - d]));
                };
                return min(four(l), four(r - 1 - half));
            }
            V best = min(values[l], values[r - 1]);
            for (int i = l + 1; i < r - 1; ++i) best = min(best, values[i]);
            return best;
        }
        if (r - l <= 2 * (group + 1)) return edges(l, r);
        V ends = edges(l, r);
        return min(ends, within((unsigned(l) + group - 1) / group, unsigned(r - 1) / group));
    }
};

#endif

/**
 * @brief 静的区間最小値(Static RMQ)
 */
