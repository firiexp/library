#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_DETAIL_OFFLINE_RECTANGLE_SWEEP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_DETAIL_OFFLINE_RECTANGLE_SWEEP_CPP

#include "../../wavelet_matrix/wavelet_matrix_common.cpp"

namespace offline_rectangle_detail {

template<bool RectangleAdd, class T, class Coord, class Operation>
vector<T> solve(const vector<Operation> &ops) {
    int n = (int)ops.size();
    int first_query = 0;
    while (first_query < n && ops[first_query].type == 0) ++first_query;
    if (first_query == n) return {};
    while (ops[n - 1].type == 0) --n;

    vector<int> queries(n + 1);
    for (int t = 0; t < n; ++t) queries[t + 1] = queries[t] + ops[t].type;
    vector<T> answers(queries[n], T(0));
    int points = RectangleAdd ? queries[n] : n - queries[n];
    if (!points || queries[n] == n) return answers;
    auto direct = [&](int l, int r) {
        for (int j = l; j < r; ++j) if (ops[j].type) {
            for (int i = l; i < j; ++i) if (!ops[i].type) {
                const auto &point = ops[RectangleAdd ? j : i];
                const auto &rect = ops[RectangleAdd ? i : j];
                if (!(point.x < rect.x) && point.x < rect.z && !(point.y < rect.y) && point.y < rect.u) {
                    answers[queries[j]] += ops[i].w;
                }
            }
        }
    };
    if (queries[n] <= 4) {
        direct(0, n);
        return answers;
    }

    struct Event {
        int time, low, high;
        bool query, subtract;
    };
    vector<Event> events;
    int height;
    {
        auto is_point = [&](int t) { return bool(ops[t].type) == RectangleAdd; };
        auto ranks = [&](auto lo, auto hi, vector<int> &rank) {
            vector<Coord> values;
            vector<int> pos(points);
            using U = unsigned long long;
            int shift = 0;
            vector<int> begin;
            if constexpr (is_integral_v<Coord> && sizeof(Coord) <= 8) {
                vector<Coord> coords;
                coords.reserve(points);
                for (int t = 0; t < n; ++t) if (is_point(t)) coords.push_back(ops[t].*lo);
                wavelet_matrix_detail::compress_values(coords, pos, values);
                U width = U(values.back()) - U(values.front());
                while ((width >> shift) > 2 * values.size()) ++shift;
                begin.resize((width >> shift) + 2);
                for (Coord x : values) ++begin[((U(x) - U(values.front())) >> shift) + 1];
                for (int i = 1; i < (int)begin.size(); ++i) begin[i] += begin[i - 1];
            } else {
                vector<pair<Coord, int>> order;
                order.reserve(points);
                for (int t = 0; t < n; ++t) if (is_point(t)) order.emplace_back(ops[t].*lo, order.size());
                sort(order.begin(), order.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
                values.reserve(points);
                for (const auto &[x, i] : order) {
                    if (values.empty() || values.back() < x) values.push_back(x);
                    pos[i] = values.size() - 1;
                }
            }
            auto bound = [&](const Coord &x) {
                int l = 0, r = values.size();
                if constexpr (is_integral_v<Coord> && sizeof(Coord) <= 8) {
                    if (x <= values.front()) return 0;
                    if (values.back() < x) return r;
                    int b = (U(x) - U(values.front())) >> shift;
                    l = begin[b];
                    r = begin[b + 1];
                    if (!shift || l == r) return l;
                }
                for (int len = r - l; len > 1; len -= len / 2) {
                    int half = len / 2;
                    if (values[l + half - 1] < x) l += half;
                }
                return l + (values[l] < x);
            };
            int k = 0;
            for (int t = 0; t < n; ++t) {
                bool point = is_point(t);
                rank[t] = point ? pos[k++] : bound(ops[t].*lo);
                if (!point) rank[t + n] = bound(ops[t].*hi);
            }
            return int(values.size());
        };
        vector<int> x(2 * n), y(2 * n);
        int width = ranks(&Operation::x, &Operation::z, x);
        height = ranks(&Operation::y, &Operation::u, y);
        vector<int> head(width + 1, -1);
        auto insert = [&](int i) {
            int rank = x[i];
            x[i] = head[rank];
            head[rank] = i;
        };
        for (int t = 0; t < n; ++t) if (is_point(t)) insert(t);
        int rectangles = 0;
        for (int t = 0; t < n; ++t) if (!is_point(t)) {
            if constexpr (!RectangleAdd) assert(ops[t].x <= ops[t].z && ops[t].y <= ops[t].u);
            if (x[t] == x[t + n] || y[t] == y[t + n]) continue;
            ++rectangles;
            insert(t);
            insert(t + n);
        }
        if (!rectangles) return answers;
        events.reserve(points + 2 * rectangles);
        for (int first : head) {
            for (int i = first; i >= 0; i = x[i]) {
                int t = i < n ? i : i - n;
                bool subtract = !is_point(t) && (i >= n) == RectangleAdd;
                events.push_back({t, y[t], y[t + n], bool(ops[t].type), subtract});
            }
        }
    }

    vector<T> bit(height + 1, T(0));
    auto add = [&](int y, const T &weight) {
        for (int i = y + 1; i < (int)bit.size(); i += i & -i) bit[i] += weight;
    };
    auto clear = [&](int y) {
        for (int i = y + 1; i < (int)bit.size(); i += i & -i) bit[i] = T(0);
    };
    auto scan = [&](const vector<Event> &source, int begin, int end, int mid) {
        for (int i = begin; i < end; ++i) {
            const auto &event = source[i];
            int t = event.time;
            if (t < mid) {
                if (event.query) continue;
                const T &weight = ops[t].w;
                if constexpr (RectangleAdd) {
                    if (event.subtract) {
                        add(event.low, -weight);
                        add(event.high, weight);
                    } else {
                        add(event.low, weight);
                        add(event.high, -weight);
                    }
                } else {
                    add(event.low, weight);
                }
            } else if (event.query) {
                auto &answer = answers[queries[t]];
                if constexpr (RectangleAdd) {
                    for (int y = event.low + 1; y > 0; y -= y & -y) answer += bit[y];
                } else {
                    int lo = event.low, hi = event.high;
                    T positive = 0, negative = 0;
                    for (; hi > lo; hi -= hi & -hi) positive += bit[hi];
                    for (; lo > hi; lo -= lo & -lo) negative += bit[lo];
                    T sum = positive - negative;
                    if (event.subtract) answer = answer - sum;
                    else answer += sum;
                }
            }
        }
        if (end - begin >= height / 4) {
            fill(bit.begin(), bit.end(), T(0));
            return;
        }
        for (int i = begin; i < end; ++i) {
            const auto &event = source[i];
            if (event.time >= mid || event.query) continue;
            clear(event.low);
            if constexpr (RectangleAdd) clear(event.high);
        }
    };

    if (first_query > 0) {
        scan(events, 0, (int)events.size(), first_query);
        if (first_query + queries[n] == n) return answers;
        events.erase(remove_if(events.begin(), events.end(), [&](const Event &e) {
            return e.time < first_query;
        }), events.end());
    }
    vector<Event> scratch(events.size());
    auto divide = [&](auto &&self, vector<Event> &source, vector<Event> &dest, int begin, int end, int l, int r) -> void {
        int count = queries[r] - queries[l];
        if (count == 0 || count == r - l || begin == end) return;
        if (r - l <= 40) return direct(l, r);
        int mid = l + (r - l) / 2;
        if (mid - l > queries[mid] - queries[l] && queries[r] > queries[mid]) scan(source, begin, end, mid);
        int split = begin;
        for (int i = begin; i < end; ++i) if (source[i].time < mid) ++split;
        int left = begin, right = split;
        for (int i = begin; i < end; ++i) {
            const auto &event = source[i];
            if (event.time < mid) dest[left++] = event;
            else dest[right++] = event;
        }
        self(self, dest, source, begin, split, l, mid);
        self(self, dest, source, split, end, mid, r);
    };
    divide(divide, events, scratch, 0, (int)events.size(), first_query, n);
    return answers;
}

}

#endif

/**
 * @brief オフライン長方形クエリの共通処理
 */
