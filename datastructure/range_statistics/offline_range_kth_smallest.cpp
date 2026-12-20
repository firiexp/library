#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_KTH_SMALLEST_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_KTH_SMALLEST_CPP

#include "../wavelet_matrix/wavelet_matrix.cpp"

namespace offline_range_kth_smallest_detail {
template<class T>
T single(const vector<T>& values, array<int, 3> query) {
    auto [l, r, k] = query;
    assert(0 <= l && l < r && r <= int(values.size()) && 0 <= k && k < r - l);
    vector<T> v(values.begin() + l, values.begin() + r);
    nth_element(v.begin(), v.begin() + k, v.end());
    return v[k];
}

template<class T>
struct Solver {
    static constexpr int width = 21;
    static constexpr int small = 256;
    int n, q;
    vector<int> cur, offsets;
    int extreme = -1;
    WaveletMatrix<T> wm;

    Solver(const vector<T>& values, int q) : n(values.size()), q(q) {
        if (q < n) {
            wm.build(values);
            return;
        }
        cur.resize(n);
        wavelet_matrix_detail::compress_values(values, cur, wm.vals);
        int m = wm.vals.size();
        if (m <= 2 || (m <= 4 && n < (1 << (width - 1)))) return;
        if (n > small && m <= max(small, n / 4)) {
            int x = cur.front();
            if (m > small && (x == 0 || x == m - 1) && n - count(cur.begin(), cur.end(), x) <= n / 32) {
                extreme = x;
                offsets.resize(size_t(n) + 1);
                int kept = 0;
                for (int i = 0; i < n; ++i) {
                    if (cur[i] != x) cur[kept++] = cur[i];
                    offsets[i + 1] = kept;
                }
                cur.resize(kept);
            } else {
                wm.build_from_index_internal(move(cur));
            }
        }
    }

    template<class Read, class Write>
    void batch(Read& read, Write& write) {
        const auto& vals = wm.vals;
        auto next_query = [&]() {
            auto [l, r, k] = read();
            assert(0 <= l && l < r && r <= n && 0 <= k && k < r - l);
            return array<int, 3>{l, r, k};
        };
        if (vals.size() <= 2) {
            int count = 0;
            for (int& x : cur) {
                count += 1 - x;
                x = count;
            }
            for (int i = 0; i < q; ++i) {
                auto [l, r, k] = next_query();
                int zeros = cur[r - 1] - (l ? cur[l - 1] : 0);
                write(vals[k >= zeros]);
            }
            return;
        }

        if (vals.size() <= 4) {
            using Count = unsigned long long;
            constexpr Count ones = 1 + (1ULL << width) + (1ULL << (2 * width));
            constexpr Count high = ones << (width - 1);
            vector<Count> pref(n + 1);
            for (int i = 0; i < n; ++i) pref[i + 1] = pref[i] + (ones << (cur[i] * width));
            for (int i = 0; i < q; ++i) {
                auto [l, r, k] = next_query();
                Count counts = pref[r] - pref[l];
                Count passed = ((high + ones * k) - counts) & high;
                int index = (passed * ones) >> (3 * width - 1);
                write(vals[index]);
            }
            return;
        }

        int len = cur.size();
        vector<array<int, 3>> work(len <= small || extreme != -1 ? 0 : q);
        for (auto& query : work) query = next_query();
        auto same_range = [&](const auto& a) { return a[0] == work[0][0] && a[1] == work[0][1]; };
        if (!work.empty() && all_of(work.begin() + 1, work.end(), same_range)) {
            vector<int> count(vals.size());
            for (int i = work[0][0]; i < work[0][1]; ++i) ++count[cur[i]];
            auto it = cur.begin();
            for (int i = 0; i < int(vals.size()); ++i) it = fill_n(it, count[i], i);
            for (const auto& query : work) write(vals[cur[query[2]]]);
            return;
        }
        int bits = 0;
        while ((1U << bits) < vals.size()) ++bits;
        size_t stride = work.empty() ? len + 1 : 0;
        vector<int> table(size_t(len) + 1 + stride * (bits - 1)), high(len);
        int *pref = table.data();
        for (int b = bits - 1; b > 0; --b) {
            int mid = 0;
            for (int i = 0; i < len; ++i) {
                int v = cur[i];
                cur[mid] = high[i - mid] = v;
                mid += 1 - ((v >> b) & 1);
                pref[i + 1] = mid;
            }
            copy_n(high.begin(), len - mid, cur.begin() + mid);

            for (auto& [l, r, k] : work) {
                int x = pref[l], y = pref[r];
                int mask = -(k >= y - x);
                l = x + (((mid - x) + (l - x)) & mask);
                r = y + (((mid - y) + (r - y)) & mask);
                k -= (y - x) & mask;
            }
            pref += stride;
        }
        for (int i = 0; i < len; ++i) pref[i + 1] = pref[i] + 1 - (cur[i] & 1);
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = work.empty() ? next_query() : work[i];
            if (extreme != -1) {
                int count = r - l;
                l = offsets[l];
                r = offsets[r];
                if (extreme == 0) k -= count - (r - l);
                if (k < 0 || k >= r - l) {
                    write(vals[extreme]);
                    continue;
                }
            }
            for (auto row = table.data(); row != pref; row += stride) {
                int x = row[l], y = row[r];
                if (k < y - x) {
                    l = x;
                    r = y;
                } else {
                    l = row[len] + l - x;
                    r = row[len] + r - y;
                    k -= y - x;
                }
            }
            int index = (cur[l] & ~1) | (k >= pref[r] - pref[l]);
            write(vals[index]);
        }
    }
};
}

template<class T, class Read, class Write>
void offline_range_kth_smallest(const vector<T>& values, int q, Read read, Write write) {
    assert(q >= 0);
    if (!q) return;
    if (q == 1) {
        write(offline_range_kth_smallest_detail::single(values, read()));
        return;
    }
    offline_range_kth_smallest_detail::Solver<T> solver(values, q);
    if (solver.wm.n) {
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = read();
            write(solver.wm.kth_smallest(l, r, k));
        }
    } else {
        solver.batch(read, write);
    }
}

template<class T>
vector<T> offline_range_kth_smallest(const vector<T>& values, const vector<array<int, 3>>& queries) {
    if (queries.empty()) return {};
    if (queries.size() == 1) return {offline_range_kth_smallest_detail::single(values, queries[0])};
    offline_range_kth_smallest_detail::Solver<T> solver(values, queries.size());
    vector<T> result;
    result.reserve(queries.size());
    if (solver.wm.n) {
        for (auto [l, r, k] : queries) result.push_back(solver.wm.kth_smallest(l, r, k));
    } else {
        auto read = [it = queries.begin()]() mutable { return *it++; };
        auto write = [&](const T& x) { result.push_back(x); };
        solver.batch(read, write);
    }
    return result;
}

#endif

/**
 * @brief 区間内で k 番目に小さい値の一括計算
 */
