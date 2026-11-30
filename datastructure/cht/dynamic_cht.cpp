template<class T, bool get_max = false>
class DynamicCHT {
    static_assert((is_integral_v<T> && is_signed_v<T> && sizeof(T) <= 8) || is_floating_point_v<T>);
    using Bound = conditional_t<is_integral_v<T>, __int128, T>;

    struct Line {
        T a;
        mutable T b;
        mutable Bound last;

        bool operator<(const Line &other) const { return get_max ? a < other.a : a > other.a; }
        bool operator<(Bound x) const { return last < x; }
    };
    using Hull = set<Line, less<>>;
    Hull hull;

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
            Bound numerator = Bound(low.b) - high.b;
            Bound denominator = Bound(high.a) - low.a;
            return numerator / denominator - (numerator % denominator < 0);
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
    bool update_end(Iterator line, Iterator right) {
        if (right == hull.end()) {
            if constexpr (is_integral_v<T>) line->last = numeric_limits<Bound>::max();
            else line->last = numeric_limits<T>::infinity();
            return false;
        }
        line->last = intersection(*line, *right);
        return line->last >= right->last;
    }

public:
    void add_line(T a, T b) {
        auto [line, inserted] = hull.insert({a, b, 0});
        if (!inserted) {
            if (get_max ? b <= line->b : b >= line->b) return;
            line->b = b;
        }
        auto right = next(line);
        while (update_end(line, right)) right = hull.erase(right);
        if (line == hull.begin()) return;
        auto left = prev(line);
        if (update_end(left, line)) update_end(left, hull.erase(line));
        while (left != hull.begin()) {
            auto before = prev(left);
            if (before->last < left->last) break;
            update_end(before, hull.erase(left));
            left = before;
        }
    }

    T query(T x) const {
        assert(!hull.empty());
        const Line &line = *hull.lower_bound(Bound(x));
        if constexpr (is_integral_v<T>) return Bound(line.a) * x + line.b;
        else return fma(line.a, x, line.b);
    }
};

/**
 * @brief 直線の追加と最小値・最大値クエリ（動的 CHT）
 */
