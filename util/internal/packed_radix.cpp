#ifndef FIRIEXP_LIBRARY_UTIL_INTERNAL_PACKED_RADIX_CPP
#define FIRIEXP_LIBRARY_UTIL_INTERNAL_PACKED_RADIX_CPP

namespace packed_radix_detail {
    inline void sort_by_high_word(vector<uint64_t> &keys, vector<uint64_t> &buf) {
        if (is_sorted(keys.begin(), keys.end(), [](uint64_t a, uint64_t b) {
            return (a >> 32) < (b >> 32);
        })) return;
        int hist[3][2048] = {};
        for (uint64_t v : keys) {
            ++hist[0][(v >> 32) & 2047];
            ++hist[1][(v >> 43) & 2047];
            ++hist[2][v >> 54];
        }
        buf.resize(keys.size());
        for (int j = 0; j < 3; ++j) {
            int sum = 0;
            bool skip = false;
            for (int &count : hist[j]) {
                skip |= count == (int)keys.size();
                int n = count;
                count = sum;
                sum += n;
            }
            if (skip) continue;
            for (uint64_t v : keys) buf[hist[j][(v >> (32 + j * 11)) & 2047]++] = v;
            keys.swap(buf);
        }
    }
}

#endif

/**
 * @brief 上位32ビットを使う安定基数ソート
 */
