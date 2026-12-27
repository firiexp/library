#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_SLOPE_TRICK_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_SLOPE_TRICK_CPP

#include "../internal/quaternary_heap.cpp"

template<class T>
struct SlopeTrick {
    static constexpr T INF = numeric_limits<T>::max() / 4;
    static constexpr bool raw_eval_cache = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8 && is_signed_v<T>;
#ifdef __SIZEOF_INT128__
    static constexpr bool wide_integer = is_same_v<T, __int128>;
    using Wide = conditional_t<wide_integer, unsigned __int128, T>;
#else
    static constexpr bool wide_integer = false;
    using Wide = T;
#endif
    using EvalSum = conditional_t<raw_eval_cache, unsigned long long, Wide>;

    T min_f = 0;
    heap_detail::QuaternaryHeap<T, less<T>> L;
    heap_detail::QuaternaryHeap<T, greater<T>> R;
    T add_l = 0, add_r = 0;

    enum Addition : unsigned char { NoAddition, LeftOnly, RightOnly, Both };

    struct CacheStatus {
        bool ready = false;
        Addition pending = NoAddition;
        operator bool() const { return ready; }
        CacheStatus &operator=(bool value) {
            ready = value;
            pending = NoAddition;
            return *this;
        }
    };

    mutable CacheStatus eval_cache_valid;
    T inserted{};
    static constexpr unsigned direct_limit = 8;
    mutable unsigned char direct_evals = 0;
    bool interleaved = false;
    mutable vector<T> eval_l, eval_r;
    mutable vector<EvalSum> eval_l_sum, eval_r_sum;

    struct Query {
        T lx, rx, min_f;
    };

private:
    static T checked(T x) {
        if constexpr (is_floating_point_v<T>) assert(isfinite(x));
        return x;
    }

    static T sum(T a, T b) {
        if constexpr (numeric_limits<T>::is_integer && numeric_limits<T>::is_signed) {
            assert(b >= 0 ? a <= numeric_limits<T>::max() - b : a >= numeric_limits<T>::min() - b);
        }
        return checked(a + b);
    }

    static T diff(T a, T b) {
        if constexpr (numeric_limits<T>::is_integer && numeric_limits<T>::is_signed) {
            assert(b >= 0 ? a >= numeric_limits<T>::min() + b : a <= numeric_limits<T>::max() + b);
        }
        return checked(a - b);
    }

    void push_L(T a) { L.push(diff(a, add_l)); }
    void push_R(T a) { R.push(diff(a, add_r)); }
    T top_L() const { return L.empty() ? -INF : sum(L.top(), add_l); }
    T top_R() const { return R.empty() ? INF : sum(R.top(), add_r); }

    static T narrow(EvalSum x) {
        if constexpr (raw_eval_cache || wide_integer) {
            if (x > EvalSum(numeric_limits<T>::max())) {
                assert(x >= EvalSum(numeric_limits<T>::min()));
                return T(-1 - static_cast<T>(~x));
            }
        }
        return checked(T(x));
    }

    static T increase(T base, T hi, T lo) {
        if constexpr (is_floating_point_v<T>) {
            if (base < 0 && hi > 0 && lo < 0)
                return hi >= -lo ? diff(sum(base, hi), lo) : sum(diff(base, lo), hi);
        }
        return sum(base, diff(hi, lo));
    }

    void raise(T hi, T lo) {
        if constexpr (raw_eval_cache || wide_integer) {
            assert(EvalSum(hi) - EvalSum(lo) <= EvalSum(numeric_limits<T>::max()) - EvalSum(min_f));
            min_f = narrow(EvalSum(min_f) + EvalSum(hi) - EvalSum(lo));
        } else min_f = increase(min_f, hi, lo);
    }

    size_t size() const { return L.size() + R.size(); }

    void invalidate_eval_cache(Addition updates = NoAddition, T value = T()) {
        if (!direct_evals && !eval_cache_valid.pending) return;
        bool cached = eval_cache_valid;
        direct_evals = cached && interleaved ? direct_limit - 1 : 0;
        interleaved = true;
        eval_cache_valid = false;
        if (cached && updates) {
            eval_cache_valid.pending = updates;
            inserted = value;
        }
    }

    void update_sorted() const {
        unsigned changes = eval_cache_valid.pending;
        unsigned left = changes & LeftOnly, right = (changes & RightOnly) != 0;
        T l = inserted, r = inserted;
        T dl = raw_eval_cache ? add_l : T(), dr = raw_eval_cache ? add_r : T();
        if (right && !eval_l.empty() && r < sum(eval_l.back(), dl)) {
            r = sum(eval_l.back(), dl);
            eval_l.pop_back();
            ++left;
        } else if (left && !eval_r.empty() && sum(eval_r.front(), dr) < l) {
            l = sum(eval_r.front(), dr);
            eval_r.erase(eval_r.begin());
            ++right;
        }
        auto insert = [](vector<T> &v, T value, T offset, unsigned k) {
            if (!k) return;
            T point = diff(value, offset);
            if constexpr (!raw_eval_cache) point = sum(point, offset);
            v.insert(lower_bound(v.begin(), v.end(), point), k, point);
        };
        insert(eval_l, l, add_l, left);
        insert(eval_r, r, add_r, right);
    }

    static bool extreme(T x) {
        if constexpr (is_floating_point_v<T>)
            return abs(x) > numeric_limits<T>::max() / 4 / T(numeric_limits<size_t>::max());
        else return false;
    }

    bool build_eval_cache() const {
        if (eval_cache_valid.pending) update_sorted();
        else {
            eval_l = L.values();
            eval_r = R.values();
            if constexpr (!raw_eval_cache) {
                auto shift_all = [](vector<T> &v, T shift) {
                    if constexpr (is_floating_point_v<T>) if (shift == 0) return;
                    for (T &a : v) a = sum(a, shift);
                };
                shift_all(eval_l, add_l);
                shift_all(eval_r, add_r);
            }
            sort(eval_l.begin(), eval_l.end());
            sort(eval_r.begin(), eval_r.end());
        }
        if constexpr (is_floating_point_v<T>) {
            if (!eval_l.empty() && (extreme(eval_l.front()) || extreme(eval_l.back()))) return false;
            if (!eval_r.empty() && (extreme(eval_r.front()) || extreme(eval_r.back()))) return false;
        }
        size_t n = eval_l.size();
        eval_l_sum.resize(n);
        if (n) eval_l_sum.back() = 0;
        for (size_t i = n; i > 1; --i) {
            EvalSum d = EvalSum(eval_l[i - 1]) - EvalSum(eval_l[i - 2]);
            eval_l_sum[i - 2] = eval_l_sum[i - 1] + d * EvalSum(n - i + 1);
        }
        eval_r_sum.resize(eval_r.size());
        if (!eval_r.empty()) eval_r_sum.front() = 0;
        for (size_t i = 1; i < eval_r.size(); ++i) {
            EvalSum d = EvalSum(eval_r[i]) - EvalSum(eval_r[i - 1]);
            eval_r_sum[i] = eval_r_sum[i - 1] + d * EvalSum(i);
        }
        eval_cache_valid = true;
        return true;
    }

    template<bool Left>
    size_t boundary(const vector<T> &v, T x) const {
        auto at = [&](size_t i) {
            T a = v[i - Left];
            if constexpr (raw_eval_cache) a = sum(a, Left ? add_l : add_r);
            return a;
        };
        auto skip = [&](size_t i) {
            T a = at(i);
            return Left ? !(x < a) : a < x;
        };
        size_t pos = 0, n = v.size();
        if (n > 8 && (Left ? skip(n - 8) : !skip(8))) {
            if (Left) pos = n - 8;
            n = 8;
        }
        while (n > 1) {
            size_t half = n / 2;
            T a = at(pos + half);
            if (a == x) return pos + half - Left;
            pos += a < x ? half : 0;
            n -= half;
        }
        return pos;
    }

    T direct_eval(T x) const {
        EvalSum ans = min_f;
        auto add = [&](T hi, T lo) {
            if constexpr (is_floating_point_v<T>) {
                if (min_f < 0) {
                    if (lo < hi) ans = increase(ans, hi, lo);
                    return;
                }
            }
            ans += EvalSum(max(hi, lo)) - EvalSum(lo);
        };
        if (!L.empty() && x < top_L())
            for (T a : L.values()) add(sum(a, add_l), x);
        if (!R.empty() && top_R() < x)
            for (T a : R.values()) add(x, sum(a, add_r));
        return narrow(ans);
    }

public:
    Query query() const {
        return {top_L(), top_R(), min_f};
    }

    void add_all(T a) {
        min_f = sum(min_f, a);
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    void add_a_minus_x(T a) {
        checked(a);
        invalidate_eval_cache(LeftOnly, a);
        if (!R.empty() && top_R() < a) {
            T b = top_R();
            raise(a, b);
            R.replace_top(diff(a, add_r));
            a = b;
        }
        push_L(a);
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    void add_x_minus_a(T a) {
        checked(a);
        invalidate_eval_cache(RightOnly, a);
        if (!L.empty() && a < top_L()) {
            T b = top_L();
            raise(b, a);
            L.replace_top(diff(a, add_l));
            a = b;
        }
        push_R(a);
    }

    void add_abs(T a) {
        checked(a);
        invalidate_eval_cache(Both, a);
        if (!L.empty() && a < top_L()) {
            T b = top_L();
            raise(b, a);
            L.replace_top(diff(a, add_l));
            push_L(a);
            push_R(b);
        } else if (!R.empty() && top_R() < a) {
            T b = top_R();
            raise(a, b);
            R.replace_top(diff(a, add_r));
            push_R(a);
            push_L(b);
        } else {
            push_L(a);
            push_R(a);
        }
    }

    void clear_right() {
        R.clear();
        invalidate_eval_cache();
    }

    void clear_left() {
        L.clear();
        invalidate_eval_cache();
    }

    void shift(T a, T b) {
        assert(a <= b);
        add_l = sum(add_l, a);
        add_r = sum(add_r, b);
        if constexpr (!raw_eval_cache) invalidate_eval_cache();
        else eval_cache_valid.pending = NoAddition;
    }

    void shift(T a) {
        shift(a, a);
    }

    T eval(T x) const {
        checked(x);
        if (extreme(x)) return direct_eval(x);
        if (!eval_cache_valid) {
            if (!interleaved && !direct_evals) direct_evals = direct_limit - 1;
            if (direct_evals < direct_limit) ++direct_evals;
            else if (direct_evals == direct_limit && !build_eval_cache()) ++direct_evals;
            if (!eval_cache_valid) return direct_eval(x);
        }
        EvalSum lx = x, rx = x;
        if constexpr (raw_eval_cache) {
            lx -= static_cast<EvalSum>(add_l);
            rx -= static_cast<EvalSum>(add_r);
        }
        EvalSum res = min_f;
        if (!L.empty() && x < top_L()) {
            size_t li = boundary<true>(eval_l, x);
            res += eval_l_sum[li] + (EvalSum(eval_l[li]) - lx) * EvalSum(eval_l.size() - li);
        }
        if (!R.empty() && top_R() < x) {
            size_t ri = boundary<false>(eval_r, x) + 1;
            res += eval_r_sum[ri - 1] + (rx - EvalSum(eval_r[ri - 1])) * EvalSum(ri);
        }
        return narrow(res);
    }

    void merge(SlopeTrick &st) {
        assert(this != &st);
        if (st.size() > size()) swap(*this, st);
        min_f = sum(min_f, st.min_f);
        for (T x : st.L.values()) add_a_minus_x(sum(x, st.add_l));
        for (T x : st.R.values()) add_x_minus_a(sum(x, st.add_r));
        st = SlopeTrick();
    }
};

#endif

/**
 * @brief Slope Trick
 */
