#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MODE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MODE_CPP

#include "../wavelet_matrix/wavelet_matrix_common.cpp"

template<class T>
class StaticRangeMode {
    struct Occurrence {
        int pos_idx, left_rem, right_rem;
    };
    vector<T> values;
    int width;
    vector<Occurrence> occurrence;
    vector<int> positions;
    vector<vector<pair<int, int>>> modes;
    int alphabet = 0;
    struct Rank {
        unsigned long long mask;
        int base;

        int before(int i) const {
            return base + __builtin_popcountll(mask & ((1ULL << (i & 63)) - 1));
        }
    };
    vector<Rank> prefix;

    int compress(vector<int>& ids) const {
        int n = values.size();
        if constexpr (is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8) {
            if (n >= 4096) {
                vector<T> unique;
                wavelet_matrix_detail::compress_values(values, ids, unique);
                return unique.size();
            }
        }
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int i, int j) { return values[i] < values[j]; });
        int kinds = 0;
        for (int i = 0; i < n; ++i) {
            if (!i || values[order[i - 1]] < values[order[i]]) ++kinds;
            ids[order[i]] = kinds - 1;
        }
        return kinds;
    }

    pair<T, int> query_small(int l, int r, int first, int last) const {
        const auto* a = prefix.data() + (l / 64) * alphabet;
        const auto* b = prefix.data() + (r / 64) * alphabet;
        int freq = 0, index = l;
        pair<int, int> best{3, 0};
        int mid_l = first * width;
        int mid_r = last * width;
        for (int id = 0; id < alphabet; ++id) {
            int begin = a[id].before(l), end = b[id].before(r);
            int f = end - begin;
            if (f < freq || !f) continue;
            int x = positions[begin], y = positions[end - 1];
            pair<int, int> key;
            if (x < mid_l) key = {1, x};
            else if (y >= mid_r) key = {2, -y};
            else key = {0, y};
            if (freq < f || key < best) {
                freq = f;
                index = x < mid_l ? x : y;
                best = key;
            }
        }
        return {values[index], freq};
    }

    pair<T, int> query_blocks(int l, int r, int first, int last) const {
        int index = l, freq = 1, prefix_end = r - 1, suffix_begin = r;
        if (first < last) {
            tie(index, freq) = modes[first][last - first - 1];
            prefix_end = first * width;
            suffix_begin = last * width;
        }
        for (int i = l; i < prefix_end; ++i) {
            auto [pos_idx, left_rem, right_rem] = occurrence[i];
            while (freq < right_rem && positions[pos_idx + freq] < r) {
                index = i;
                ++freq;
            }
        }
        for (int i = r - 1; i >= suffix_begin; --i) {
            auto [pos_idx, left_rem, right_rem] = occurrence[i];
            while (freq <= left_rem && positions[pos_idx - freq] >= l) {
                index = i;
                ++freq;
            }
        }
        return {values[index], freq};
    }

public:
    explicit StaticRangeMode(vector<T> a)
        : values(move(a)), width(max(1, int(sqrt(values.size())))) {
        int n = values.size();
        vector<int> ids(n);
        int kinds = compress(ids);
        if (kinds == n) return;
        vector<int> offsets(kinds + 1);
        for (int id : ids) ++offsets[id + 1];
        for (int i = 0; i < kinds; ++i) offsets[i + 1] += offsets[i];
        auto cursor = offsets;
        positions.resize(n);
        occurrence.resize(n);
        for (int i = 0; i < n; ++i) {
            int id = ids[i], pos_idx = cursor[id]++;
            positions[pos_idx] = i;
            occurrence[i] = {pos_idx, pos_idx - offsets[id], offsets[id + 1] - pos_idx};
        }

        if (kinds <= 16 && width >= 4 * kinds) {
            alphabet = kinds;
            cursor = offsets;
            prefix.resize((n / 64 + 1) * kinds);
            for (int i = 0; i <= n; i += 64) {
                auto row = prefix.data() + (i / 64) * kinds;
                for (int id = 0; id < kinds; ++id) row[id].base = cursor[id];
                for (int j = i; j < min(i + 64, n); ++j) {
                    int id = ids[j];
                    ++cursor[id];
                    row[id].mask |= 1ULL << (j - i);
                }
            }
            return;
        }
        int blocks = n / width;
        modes.resize(blocks);
        for (int first = 0; first < blocks; ++first) {
            vector<int> count(kinds);
            modes[first].reserve(blocks - first);
            pair<int, int> best{0, 0};
            for (int b = first; b < blocks; ++b) {
                for (int i = b * width; i < (b + 1) * width; ++i) {
                    int freq = ++count[ids[i]];
                    if (freq > best.second) best = {i, freq};
                }
                modes[first].push_back(best);
            }
        }
    }

    pair<T, int> query(int l, int r) const {
        assert(0 <= l && l < r && r <= int(values.size()));
        int first = 0, last = 0;
        if (r - l >= width) {
            first = (unsigned(l) + width - 1) / width;
            last = unsigned(r) / width;
        }
        if (positions.empty()) return {values[first < last ? first * width : l], 1};
        if (alphabet && first < last) return query_small(l, r, first, last);
        return query_blocks(l, r, first, last);
    }
};

/**
 * @brief 静的配列の区間最頻値
 */

#endif
