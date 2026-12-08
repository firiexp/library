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

public:
    explicit StaticRangeMode(vector<T> a)
        : values(move(a)), width(max(1, int(sqrt(values.size())))), occurrence(values.size()) {
        int n = values.size();
        vector<int> ids(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int i, int j) { return values[i] < values[j]; });
        vector<int> offsets{0};
        for (int k = 0; k < n; ++k) {
            if (k != 0 && values[order[k - 1]] < values[order[k]]) offsets.push_back(k);
            ids[order[k]] = int(offsets.size()) - 1;
        }
        int kinds = offsets.size();
        offsets.push_back(n);
        auto cursor = offsets;
        positions.resize(n);
        for (int i = 0; i < n; ++i) {
            int id = ids[i], pos_idx = cursor[id]++;
            positions[pos_idx] = i;
            occurrence[i] = {pos_idx, pos_idx - offsets[id], offsets[id + 1] - pos_idx};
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
        int first = l / width + (l % width != 0), last = r / width;
        int index = l, freq = 0, prefix_end = r, suffix_begin = r;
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
};

/**
 * @brief 静的配列の区間最頻値
 */
