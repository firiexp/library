#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_CPP

namespace min_plus_detail {
inline int length(size_t n, size_t m) {
    if (!n || !m) return 0;
    [[maybe_unused]] constexpr unsigned limit = ~0u >> 1;
#if defined(assert)
    assert(n <= limit && m - 1 <= limit - n);
#elif defined(LOCAL)
    if (n > limit || m - 1 > limit - n) std::abort();
#endif
    return int(n + m - 1);
}

template<bool WithArgmin, class T>
inline vector<T> both(const vector<T> &a, const vector<T> &b, vector<int> *argmin) {
    int rows = length(a.size(), b.size());
    if constexpr (WithArgmin) argmin->resize(rows);
    if (!rows) return {};
    vector<T> res(rows);
    auto u = a.begin(), v = b.begin();
    auto last_a = a.end() - 1, last_b = b.end() - 1;
    int k = 0;
    auto put = [&](const T &z) {
        res[k] = z;
        if constexpr (WithArgmin) (*argmin)[k] = int(u - a.begin());
        ++k;
    };
    put(*u + *v);
    while (u != last_a && v != last_b) {
        T x = u[1] + *v, y = *u + v[1];
        if (x < y) {
            ++u;
            put(x);
        } else {
            ++v;
            put(y);
        }
    }
    while (u != last_a) put(*++u + *v);
    while (v != last_b) put(*u + *++v);
    return res;
}

template<class T>
inline bool convex(const vector<T> &a) {
    using U = unsigned long long;
    for (size_t i = 2; i < a.size(); ++i) {
        T x = a[i - 2], y = a[i - 1], z = a[i];
        bool down = y < x, next = z < y;
        if (down != next ? next : U(z) - U(y) < U(y) - U(x)) return false;
    }
    return true;
}

inline constexpr int block_size = 2048;

template<bool WithArgmin, class F>
inline void trim(int n, int m, F f, int &lo, int &hi) {
    bool right = !WithArgmin && f(1, 1) < f(1, 0);
    auto wins = [&](int i, int j) {
        int k = i + j;
        return right ? !(f(k, i - 1) < f(k, i)) : f(k, i) < f(k, i - 1);
    };
    while (lo < hi) {
        int mid = (unsigned(lo) + hi) >> 1;
        if (wins(1, mid)) hi = mid;
        else lo = mid + 1;
    }
    int lower = max(lo - block_size, 0), upper = min(m - 1 - hi, block_size) + hi;
    for (int i = 2; i < n; ++i) {
        while (lo > lower && wins(i, lo - 1)) --lo;
        while (hi < upper && !wins(i, hi)) ++hi;
        if (hi - lo >= min(m - 1, block_size)) {
            lo = 0;
            hi = m - 1;
            break;
        }
    }
}

template<class T, class F>
inline vector<int> candidates(int n, int width, int lo, F f) {
    vector<int> cols;
    int stride = min(block_size, width);
    for (int l = 0, r; l < n; l = r) {
        r = l + min(stride, n - l);
        int k = lo + r - 1 + (width - (r - l)) / 2;
        cols.push_back(l);
        T low = f(k, l);
        for (int i = l + 1; i < r; ++i) {
            T cur = f(k, i);
            if (cur < low) {
                low = cur;
                cols.push_back(i);
            }
        }
        int mid = cols.back();
        int left = int(cols.size());
        for (int i = r - 1; i > mid; --i) {
            T cur = f(k, i);
            if (i == r - 1 || !(low < cur)) {
                low = cur;
                cols.push_back(i);
            }
        }
        reverse(cols.begin() + left, cols.end());
        if (int(cols.size()) > r / 16) return {};
    }
    return cols;
}

template<class F>
inline vector<int> sample_rows(int n, int lo, int hi, int height, int step, const vector<int> &cols, F f) {
    vector<int> samples(height);
    auto better = [&](int k, int i, int j) {
        return j <= k - lo && (i < k - hi || f(k, j) < f(k, i));
    };
    auto reduce = [&](auto &&self, const vector<int> &indices, int jump) -> void {
        int h = height / jump;
        int total = indices.empty() ? n : int(indices.size());
        int top = 0, gap = jump * step;
        vector<int> keep(min(h, total));
        for (int z = 0; z < total; ++z) {
            int j = indices.empty() ? z : indices[z];
            while (top && better(lo + top * gap - 1, keep[top - 1], j)) --top;
            if (top < h) keep[top++] = j;
        }
        keep.resize(top);
        if (h > 1) self(self, keep, jump * 2);
        int pos = 0;
        for (int i = 1; i <= h; i += 2) {
            int p = i * jump - 1, k = lo + (p + 1) * step - 1;
            int last = i == h ? keep.back() : samples[p + jump];
            int best = keep[pos];
            while (keep[pos] < last) {
                ++pos;
                if (better(k, best, keep[pos])) best = keep[pos];
            }
            samples[p] = best;
        }
    };
    reduce(reduce, cols, 1);
    return samples;
}

template<bool WithArgmin, class T>
inline vector<T> convolve(const vector<T> &first, const vector<T> &second, vector<int> *argmin) {
    int rows = length(first.size(), second.size());
    if constexpr (is_integral_v<T> && sizeof(T) <= sizeof(unsigned long long)) {
        if (min(first.size(), second.size()) >= 8 && convex(first))
            return both<WithArgmin>(first, second, argmin);
    }
    if constexpr (WithArgmin) argmin->resize(rows);
    if (!rows) return {};
    int n = int(first.size()), m = int(second.size());
    vector<T> res(rows);
    auto f = [&](int k, int i) -> T { return first[i] + second[k - i]; };
    auto put = [&](int k, int i) {
        res[k] = f(k, i);
        if constexpr (WithArgmin) (*argmin)[k] = i;
    };
    if (m <= 6 || n <= 2) {
        for (int k = 0; k < rows; ++k) {
            int l = max(0, k - m + 1), r = min(k, n - 1);
            T v = f(k, l);
            for (int j = l + 1; j <= r; ++j) {
                T x = f(k, j);
                if (x < v) l = j, v = x;
            }
            res[k] = v;
            if constexpr (WithArgmin) (*argmin)[k] = l;
        }
        return res;
    }
    int lo = 0, hi = m - 1;
    if (min(n, m) >= 128) trim<WithArgmin>(n, m, f, lo, hi);
    for (int k = 0; k < lo; ++k) put(k, 0);
    for (int k = n + hi; k < rows; ++k) put(k, n - 1);
    if (lo == hi) {
        for (int i = 0; i < n; ++i) put(i + lo, i);
        return res;
    }
    int width = hi - lo + 1;
    vector<int> cols;
    if (min(n, width) >= 128) cols = candidates<T>(n, width, lo, f);
    int count = cols.empty() ? n : int(cols.size());
    int grain = cols.empty() ? block_size : 32;
    int active = n + hi - lo;
    int step = count < grain ? active : grain * (active / count);
    vector<int> samples;
    if (min(count, width) >= grain)
        samples = sample_rows(n, lo, hi, active / step, step, cols, f);
    auto finish = [&](auto direct) {
        constexpr bool raw = decltype(direct)::value;
        auto at = [&](int i) { return raw ? i : cols[i]; };
        auto solve = [&](auto &&self, int l, int r, int a, int b) -> void {
            while (l < r) {
                if (a == b) {
                    int pos = at(a);
                    for (int k = l; k < r; ++k) res[k] = f(k, pos);
                    if constexpr (WithArgmin) fill(argmin->begin() + l, argmin->begin() + r, pos);
                    return;
                }
                int k = (unsigned(l) + r - 1) >> 1;
                if (raw && width >= 128) {
                    if (b + hi - (r - 1) <= 8) k = r - 1;
                    else if (l - lo - a <= 8) k = l;
                }
                int i = a, end = b;
                if constexpr (raw) {
                    i = max(a, k - hi);
                    end = min(b, k - lo);
                } else {
                    while (at(i) < k - hi) ++i;
                    while (at(end) > k - lo) --end;
                }
                int best = i;
                T value = f(k, at(i));
                ++i;
                if (raw && end - i >= 31) {
                    for (; i < end; i += 2) {
                        T x = f(k, i), y = f(k, i + 1);
                        bool right = y < x;
                        T v = right ? y : x;
                        if (v < value) {
                            best = i + int(right);
                            value = v;
                        }
                    }
                }
                for (; i <= end; ++i) {
                    T x = f(k, at(i));
                    if (x < value) {
                        best = i;
                        value = x;
                    }
                }
                res[k] = value;
                if constexpr (WithArgmin) (*argmin)[k] = at(best);
                if (k == l) {
                    ++l;
                    a = best;
                    continue;
                }
                if (k + 1 < r) self(self, k + 1, r, best, b);
                r = k;
                b = best;
            }
        };
        int start = lo, left = 0, right = 0;
        for (int i : samples) {
            if constexpr (raw) right = i;
            else while (cols[right] < i) ++right;
            int k = start + step - 1;
            solve(solve, start, k, left, right);
            put(k, i);
            left = right;
            start = k + 1;
        }
        if (start < n + hi) solve(solve, start, n + hi, left, count - 1);
    };
    if (cols.empty()) finish(true_type{});
    else finish(false_type{});
    return res;
}
}

template<class T>
inline vector<T> min_plus_convolution_arbitrary_convex(const vector<T> &a, const vector<T> &b) {
    return min_plus_detail::convolve<false>(a, b, nullptr);
}

template<class T>
inline vector<T> min_plus_convolution_convex_arbitrary(const vector<T> &a, const vector<T> &b) {
    return min_plus_detail::convolve<false>(b, a, nullptr);
}

template<class T>
inline vector<T> min_plus_convolution_convex_convex(const vector<T> &a, const vector<T> &b) {
    return min_plus_detail::both<false>(a, b, nullptr);
}

#endif

/**
 * @brief min-plus畳み込み(Min-Plus Convolution)
 */
