#ifndef FIRIEXP_LIBRARY_GEOMETRY_BASIC_ARGSORT_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_BASIC_ARGSORT_CPP

#include "int_point.cpp"

namespace geometry_argsort_detail {
template <class Wide, class T>
int compare(T ax, T ay, T bx, T by) {
    auto half = [](T x, T y) { return y ? (y < 0 ? -1 : 1) : int(x < 0); };
    int a = half(ax, ay), b = half(bx, by);
    if (a != b) return a < b ? -1 : 1;
    Wide lhs = Wide(ax) * by, rhs = Wide(ay) * bx;
    return lhs > rhs ? -1 : lhs < rhs ? 1 : 0;
}

inline unsigned long long key(IntPoint p, int part) {
    using U = unsigned long long;
    constexpr U mid = U(1) << 63;
    if (p.y == 0) return p.x < 0 ? ~U(0) : mid;
    U x = p.x < 0 ? -U(p.x) : U(p.x);
    U y = p.y < 0 ? -U(p.y) : U(p.y);
    __uint128_t numerator = __uint128_t(y) * ((mid >> 1) - 2);
    __uint128_t denominator = __uint128_t(x) + y;
    if (part) {
        for (int i = 0; i < part; ++i) numerator = (numerator % denominator) << 64;
        U fraction = numerator / denominator;
        return (p.x < 0) == (p.y < 0) ? fraction : ~fraction;
    }
    U t = numerator / denominator;
    U lower = p.x < 0 ? 1 + t : mid - 2 - t;
    return p.y < 0 ? lower : ~lower;
}
}

using Ar2 = array<int, 2>;

inline void argsort(vector<Ar2> &v) {
    sort(v.begin(), v.end(), [](const Ar2 &a, const Ar2 &b) {
        return geometry_argsort_detail::compare<long long>(a[0], a[1], b[0], b[1]) < 0;
    });
}

inline void argsort(vector<IntPoint> &v) {
    sort(v.begin(), v.end(), [](const IntPoint &a, const IntPoint &b) {
        return geometry_argsort_detail::compare<__int128>(a.x, a.y, b.x, b.y) < 0;
    });
}

inline vector<int> arg_sort_indices(const vector<IntPoint> &v) {
    vector<int> order(v.size());
    iota(order.begin(), order.end(), 0);
    auto less = [&](int i, int j) {
        int c = geometry_argsort_detail::compare<__int128>(v[i].x, v[i].y, v[j].x, v[j].y);
        return c < 0 || (c == 0 && i < j);
    };
    int n = v.size();
    if (n <= 512) {
        sort(order.begin(), order.end(), less);
        return order;
    }
    if (is_sorted(order.begin(), order.end(), less)) return order;
    if (is_sorted(order.rbegin(), order.rend(), less)) {
        reverse(order.begin(), order.end());
        return order;
    }

    vector<unsigned long long> keys(n);
    for (int i = 0; i < n; ++i) keys[i] = geometry_argsort_detail::key(v[i], 0);
    vector<int> tmp(n);
    auto cmp = [&](int i, int j) {
        return keys[i] != keys[j] ? keys[i] < keys[j] : less(i, j);
    };
    auto divide = [&](auto&& self, int l, int r, int part) -> void {
        if (r - l <= 1 || is_sorted(order.begin() + l, order.begin() + r, cmp)) return;
        if (r - l <= 512) {
            sort(order.begin() + l, order.begin() + r, cmp);
            return;
        }
        auto low = keys[order[l]], high = low;
        for (int i = l + 1; i < r; ++i) {
            low = min(low, keys[order[i]]);
            high = max(high, keys[order[i]]);
        }
        if (low == high) {
            if (part == 2) {
                sort(order.begin() + l, order.begin() + r, less);
                return;
            }
            for (int i = l; i < r; ++i) {
                int j = order[i];
                keys[j] = geometry_argsort_detail::key(v[j], part + 1);
            }
            self(self, l, r, part + 1);
            return;
        }
        constexpr int bits = 14;
        int shift = max(0, 64 - bits - __builtin_clzll(high - low));
        auto bucket = [&](int i) { return int((keys[i] - low) >> shift); };
        vector<int> ends(((high - low) >> shift) + 1);
        for (int i = l; i < r; ++i) ++ends[bucket(order[i])];
        int start = l;
        for (int& x : ends) {
            int count = x;
            x = start;
            start += count;
        }
        for (int i = l; i < r; ++i) tmp[ends[bucket(order[i])]++] = order[i];
        copy(tmp.begin() + l, tmp.begin() + r, order.begin() + l);
        for (int end : ends) {
            if (l < end) self(self, l, end, part);
            l = end;
        }
    };
    divide(divide, 0, n, 0);
    return order;
}

#endif

/**
 * @brief 偏角ソート(Argument Sort)
 */
