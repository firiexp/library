#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_DYNAMIC_CHT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_DYNAMIC_CHT_CPP

template<class T, bool get_max = false>
class DynamicCHT {
    static_assert((is_integral_v<T> && is_signed_v<T> && sizeof(T) <= 8) || is_floating_point_v<T>);
    using Bound = conditional_t<is_integral_v<T>, __int128, T>;

    struct Line {
        T a;
        mutable T b;
        mutable T last;
        mutable int id;

        bool operator<(const Line &other) const { return get_max ? a < other.a : a > other.a; }
        bool operator<(T x) const { return last < x; }
    };
    using Hull = set<Line, less<>>;
    Hull hull;
    int next_id = 0;

    static long double scaled_difference(long double a, long double b, int &exponent) {
        long double diff = a - b;
        if (isfinite(diff)) return frexp(diff, &exponent);
        long double mantissa = frexp(a / 2 - b / 2, &exponent);
        ++exponent;
        return mantissa;
    }

    static Bound intersection(const Line &left, const Line &right) {
        const Line &low = get_max ? left : right;
        const Line &high = get_max ? right : left;
        if constexpr (is_integral_v<T>) {
            using U = unsigned long long;
            U d = U(high.a) - U(low.a);
            if (low.b >= high.b) return (U(low.b) - U(high.b)) / d;
            return -1 - Bound((U(high.b) - U(low.b) - 1) / d);
        } else {
            if (low.b == high.b) return 0;
            int intercept_exp, slope_exp;
            long double numerator = scaled_difference(low.b, high.b, intercept_exp);
            long double denominator = scaled_difference(high.a, low.a, slope_exp);
            auto bound = [&](long double direction) -> T {
                long double num = nextafter(numerator, direction);
                long double den = nextafter(denominator, numerator < 0 ? direction : -direction);
                long double quotient = nextafter(num / den, direction);
                return scalbn(quotient, intercept_exp - slope_exp);
            };
            constexpr T inf = numeric_limits<T>::infinity();
            T first = max(bound(-inf), -numeric_limits<T>::max());
            T last = bound(inf);
            for (T x = first; x <= last && isfinite(x); x = nextafter(x, inf)) {
                if (fma(low.a, x, low.b) < fma(high.a, x, high.b)) return nextafter(x, -inf);
            }
            return last;
        }
    }

    using Iterator = typename Hull::iterator;
    void insert_integer(Line line) {
        constexpr Bound low = Bound(numeric_limits<T>::lowest()) - 1;
        constexpr Bound high = numeric_limits<T>::max();
        auto pos = hull.lower_bound(line);
        bool replace = pos != hull.end() && pos->a == line.a;
        if (replace && (get_max ? line.b <= pos->b : line.b >= pos->b)) return;
        auto left = pos == hull.begin() ? hull.end() : prev(pos);
        auto right = replace ? next(pos) : pos;
        auto left_end = [&] { return left == hull.end() ? low : intersection(*left, line); };
        auto line_end = [&] { return right == hull.end() ? high : intersection(line, *right); };
        Bound l = left_end(), r = line_end();
        if (l >= r || l >= high || r <= low) return;
        while (right != hull.end() && r >= right->last) {
            right = hull.erase(right);
            r = line_end();
        }
        while (left != hull.end()) {
            auto before = left == hull.begin() ? hull.end() : prev(left);
            if (l > (before == hull.end() ? low : Bound(before->last))) {
                left->last = T(l);
                break;
            }
            hull.erase(left);
            left = before;
            l = left_end();
        }
        assert(low <= l && l < r && r <= high);
        if (replace) {
            pos->b = line.b;
            pos->id = line.id;
            pos->last = T(r);
        } else {
            line.last = T(r);
            hull.insert(right, line);
        }
    }

    bool update_floating_end(Iterator line, Iterator right) {
        if (right == hull.end()) {
            line->last = numeric_limits<T>::infinity();
            return false;
        }
        line->last = intersection(*line, *right);
        return line->last >= right->last;
    }

public:
    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        assert(next_id < numeric_limits<int>::max());
        ++next_id;
        if constexpr (is_integral_v<T>) {
            insert_integer({a, b, 0, id});
        } else {
            auto [line, inserted] = hull.insert({a, b, 0, id});
            if (!inserted) {
                if (get_max ? b <= line->b : b >= line->b) return id;
                line->b = b;
                line->id = id;
            }
            auto right = next(line);
            while (update_floating_end(line, right)) right = hull.erase(right);
            if (line == hull.begin()) return id;
            auto left = prev(line);
            if (update_floating_end(left, line)) update_floating_end(left, hull.erase(line));
            while (left != hull.begin()) {
                auto before = prev(left);
                if (before->last < left->last) break;
                update_floating_end(before, hull.erase(left));
                left = before;
            }
        }
        return id;
    }

    pair<T, int> query_with_id(T x) const {
        if (hull.empty()) return {get_max ? -INF<T> : INF<T>, -1};
        const Line &line = *hull.lower_bound(x);
        if constexpr (is_integral_v<T>) return pair<T, int>{T(Bound(line.a) * x + line.b), line.id};
        else return pair<T, int>{fma(line.a, x, line.b), line.id};
    }

    T query(T x) const {
        return query_with_id(x).first;
    }
};

#endif

/**
 * @brief CHT (傾きを任意の順に追加する、動的)
 */
