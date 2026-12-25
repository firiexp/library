#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MODE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MODE_CPP

#include "../wavelet_matrix/wavelet_matrix_common.cpp"

template<class T>
class StaticRangeMode {
    struct Occurrence {
        int pos_idx, left_rem, right_rem;
    };
    struct Mode {
        int index, freq, second;
    };
    vector<T> values;
    int width;
    vector<Occurrence> occurrence;
    vector<int> positions;
    vector<vector<Mode>> modes;
    static constexpr int small = 64;
    int alphabet = 0;
    vector<unsigned char> code;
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

    void build_modes(const vector<int> &ids, const vector<int> &offsets, vector<int> &cursor) {
        width += width / 4;
        int blocks = int(values.size()) / width;
        modes.resize(blocks);
        struct Hit { int id, index, rank; };
        vector<vector<Hit>> hits(blocks);
        cursor = offsets;
        for (int b = 0; b < blocks; ++b) {
            int end = (b + 1) * width;
            hits[b].reserve(width);
            for (int i = b * width; i < end; ++i) {
                int id = ids[i], p = cursor[id]++;
                int last = offsets[id + 1];
                if (last - offsets[id] > 1 && (p + 1 == last || positions[p + 1] >= end))
                    hits[b].push_back({id, i, p + 1});
            }
        }
        cursor = offsets;
        for (int first = 0; first < blocks; ++first) {
            modes[first].reserve(blocks - first);
            Mode best{first * width, 1, 1};
            for (int b = first; b < blocks; ++b) {
                for (auto [id, i, rank] : hits[b]) {
                    int freq = rank - cursor[id];
                    if (freq <= best.second) continue;
                    if (freq > best.freq) {
                        if (ids[best.index] != id) best.second = best.freq;
                        best.index = i;
                        best.freq = freq;
                    } else best.second = freq;
                }
                modes[first].push_back(best);
            }
            for (auto item : hits[first]) cursor[item.id] = item.rank;
        }
    }

    pair<T, int> query_small(int l, int r) const {
        int high = 0;
        if (r - l <= alphabet * 2) {
            int index = l;
            unsigned char count[small]{};
            for (int i = l; i < r; ++i) {
                int f = ++count[code[i]];
                if (high < f) high = f, index = i;
            }
            return {values[index], high};
        }
        int id = 0;
        const Rank *a = prefix.data() + (l / 64) * alphabet;
        const Rank *b = prefix.data() + (r / 64) * alphabet;
        for (int i = 0; i < alphabet; ++i) {
            int f = b[i].before(r) - a[i].before(l);
            if (high < f) high = f, id = i;
        }
        return {values[positions[b[id].before(r) - 1]], high};
    }

    pair<T, int> query_blocks(int l, int r, int first, int last) const {
        int index = l, freq = 1, prefix_end = r - 1, suffix_begin = r;
        if (first < last) {
            auto inner = modes[first][last - first - 1];
            index = inner.index;
            freq = inner.freq;
            prefix_end = first * width;
            suffix_begin = last * width;
            if (first && last < int(modes.size())) {
                auto [at, high, second] = modes[first - 1][last - first + 1];
                if (high == freq) return {values[index], freq};
                second = max(second, freq);
                if (high > second) {
                    int b = occurrence[at].pos_idx + 1, a = b - high;
                    while (b - a >= second && positions[a] < l) ++a;
                    while (b - a >= second && positions[b - 1] >= r) --b;
                    if (b - a >= second) return {values[positions[a]], b - a};
                }
            }
            if (first && modes[first - 1][last - first].freq == freq) prefix_end = l;
            else if (last < int(modes.size()) && modes[first][last - first].freq == freq) suffix_begin = r;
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
        : values(std::move(a)), width(max(1, int(sqrt(values.size())))) {
        int n = values.size();
        vector<int> ids(n);
        int kinds = compress(ids);
        if (kinds == n) return;
        vector<int> offsets(kinds + 1);
        for (int id : ids) ++offsets[id + 1];
        for (int i = 0; i < kinds; ++i) offsets[i + 1] += offsets[i];
        auto cursor = offsets;
        positions.resize(n);
        if (kinds <= small) {
            alphabet = kinds;
            code.assign(ids.begin(), ids.end());
            prefix.resize((values.size() / 64 + 1) * kinds);
            for (int block = 0; block <= n / 64; ++block) {
                int i = 64 * block;
                auto row = prefix.data() + block * kinds;
                for (int id = 0; id < kinds; ++id) row[id].base = cursor[id];
                for (int j = i; j < i + min(64, n - i); ++j) {
                    positions[cursor[ids[j]]++] = j;
                    row[ids[j]].mask |= 1ULL << (j - i);
                }
            }
            return;
        }
        for (int i = 0; i < n; ++i) positions[cursor[ids[i]]++] = i;
        build_modes(ids, offsets, cursor);
        occurrence.resize(n);
        for (int id = 0; id < kinds; ++id) {
            for (int i = offsets[id]; i < offsets[id + 1]; ++i)
                occurrence[positions[i]] = {i, i - offsets[id], offsets[id + 1] - i};
        }
    }

    pair<T, int> query(int l, int r) const {
        assert(0 <= l && l < r && r <= int(values.size()));
        if (positions.empty()) return {values[l], 1};
        if (alphabet) return query_small(l, r);
        int first = 0, last = 0;
        if (r - l >= width) {
            first = (unsigned(l) + width - 1) / width;
            last = unsigned(r) / width;
        }
        return query_blocks(l, r, first, last);
    }
};

/**
 * @brief 静的配列の区間最頻値
 */

#endif
