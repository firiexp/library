#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_CPP

template<class T, bool WithArgmin = false, class F>
vector<T> min_plus_convolution_monotone(int n, int m, F f, vector<int> *argmin = nullptr) {
    vector<T> res(n + m - 1);
    if (m <= 6) {
        for (int k = 0; k < n + m - 1; ++k) {
            int best = max(0, k - (m - 1));
            T value = f(k, best);
            for (int i = best + 1; i <= min(k, n - 1); ++i) {
                T x = f(k, i);
                if (x < value) best = i, value = x;
            }
            res[k] = value;
            if constexpr (WithArgmin) (*argmin)[k] = best;
        }
        return res;
    }
    auto dfs = [&](auto &&self, int left, int right, int opt_left, int opt_right) -> void {
        if (opt_left == opt_right) {
            for (int k = left; k <= right; ++k) res[k] = f(k, opt_left);
            if constexpr (WithArgmin) fill(argmin->begin() + left, argmin->begin() + right + 1, opt_left);
            return;
        }
        int mid = (unsigned(left) + right) >> 1;
        int from = max(opt_left, mid - (m - 1));
        int to = min(opt_right, mid);
        int best = from;
        T best_value = f(mid, from);
        int i = from + 1;
        if (to - from >= 32) {
            for (; i < to; i += 2) {
                T a = f(mid, i), b = f(mid, i + 1);
                bool second = b < a;
                T value = second ? b : a;
                if (value < best_value) {
                    best = i + int(second);
                    best_value = value;
                }
            }
        }
        for (; i <= to; ++i) {
            T value = f(mid, i);
            if (value < best_value) {
                best = i;
                best_value = value;
            }
        }
        res[mid] = best_value;
        if constexpr (WithArgmin) (*argmin)[mid] = best;
        if (left < mid) self(self, left, mid - 1, opt_left, best);
        if (mid < right) self(self, mid + 1, right, best, opt_right);
    };
    dfs(dfs, 0, n + m - 2, 0, n - 1);
    return res;
}

template<class T>
vector<T> min_plus_convolution_arbitrary_convex(const vector<T> &a, const vector<T> &b) {
    if (a.empty() || b.empty()) return {};
    int n = a.size(), m = b.size();
    return min_plus_convolution_monotone<T>(n, m, [&](int k, int i) {
        return a[i] + b[k - i];
    });
}

template<class T>
vector<T> min_plus_convolution_convex_arbitrary(const vector<T> &a, const vector<T> &b) {
    return min_plus_convolution_arbitrary_convex(b, a);
}

template<class T, bool WithArgmin>
vector<T> min_plus_convolution_convex_convex_internal(const vector<T> &a, const vector<T> &b, vector<int> *argmin) {
    if (a.empty() || b.empty()) return {};
    int n = a.size(), m = b.size();
    vector<T> res(n + m - 1);
    int i = 0, j = 0;
    res[0] = a[0] + b[0];
    if constexpr (WithArgmin) (*argmin)[0] = 0;
    for (int k = 1; k < n + m - 1; ++k) {
        if (i == n - 1) {
            ++j;
        } else if (j == m - 1) {
            ++i;
        } else if (a[i + 1] + b[j] < a[i] + b[j + 1]) {
            ++i;
        } else {
            ++j;
        }
        res[k] = a[i] + b[j];
        if constexpr (WithArgmin) (*argmin)[k] = i;
    }
    return res;
}

template<class T>
vector<T> min_plus_convolution_convex_convex(const vector<T> &a, const vector<T> &b) {
    return min_plus_convolution_convex_convex_internal<T, false>(a, b, nullptr);
}

#endif

/**
 * @brief min-plus畳み込み(Min-Plus Convolution)
 */
