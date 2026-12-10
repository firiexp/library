#ifndef FIRIEXP_LIBRARY_OFFLINE_RECTANGLE_SWEEP_CPP
#define FIRIEXP_LIBRARY_OFFLINE_RECTANGLE_SWEEP_CPP

namespace offline_rectangle_detail {

template<bool RectangleAdd, class T, class Coord, class Operation>
vector<T> solve(const vector<Operation> &ops) {
    int n = (int)ops.size();
    int first_query = 0;
    while (first_query < n && ops[first_query].type == 0) ++first_query;
    if (first_query == n) return {};
    while (ops[n - 1].type == 0) --n;

    vector<int> queries(n + 1);
    vector<Coord> ys;
    ys.reserve(n);
    for (int t = 0; t < n; ++t) {
        bool query = ops[t].type == 1;
        queries[t + 1] = queries[t] + query;
        if (query == RectangleAdd) ys.push_back(ops[t].y);
    }
    vector<T> answers(queries[n], T(0));
    if (ys.empty()) return answers;
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());

    struct Event {
        int time, low, high;
        bool query, subtract;
    };
    vector<Event> events;
    {
        struct OrderedEvent {
            Coord x;
            Event event;
        };
        vector<OrderedEvent> ordered;
        ordered.reserve(RectangleAdd ? 2 * n - queries[n] : n + queries[n]);
        auto rank = [&](const Coord &y) {
            return int(lower_bound(ys.begin(), ys.end(), y) - ys.begin());
        };
        for (int t = 0; t < n; ++t) {
            const auto &op = ops[t];
            bool query = op.type == 1;
            if (query == RectangleAdd) {
                ordered.push_back({op.x, {t, rank(op.y), 0, query, false}});
            } else {
                int low = rank(op.y), high = rank(op.u);
                if constexpr (!RectangleAdd) {
                    assert(op.x <= op.z && op.y <= op.u);
                }
                if (low == high || op.x == op.z) continue;
                ordered.push_back({op.x, {t, low, high, query, !RectangleAdd}});
                ordered.push_back({op.z, {t, low, high, query, RectangleAdd}});
            }
        }
        sort(ordered.begin(), ordered.end(), [&](const OrderedEvent &a, const OrderedEvent &b) {
            if (a.x < b.x) return true;
            if (b.x < a.x) return false;
            if constexpr (RectangleAdd) return a.event.query < b.event.query;
            return a.event.query > b.event.query;
        });
        events.reserve(ordered.size());
        for (const auto &event : ordered) events.push_back(event.event);
    }

    vector<T> bit(ys.size() + 1, T(0));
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
        for (int i = begin; i < end; ++i) {
            const auto &event = source[i];
            if (event.time >= mid || event.query) continue;
            clear(event.low);
            if constexpr (RectangleAdd) clear(event.high);
        }
    };

    if (first_query > 0) {
        scan(events, 0, (int)events.size(), first_query);
        events.erase(remove_if(events.begin(), events.end(), [&](const Event &e) {
            return e.time < first_query;
        }), events.end());
    }
    vector<Event> scratch(events.size());
    auto divide = [&](auto &&self, vector<Event> &source, vector<Event> &dest, int begin, int end, int l, int r) -> void {
        int count = queries[r] - queries[l];
        if (count == 0 || count == r - l || begin == end) return;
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
