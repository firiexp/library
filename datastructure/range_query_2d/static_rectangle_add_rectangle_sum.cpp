#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_ADD_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_ADD_RECTANGLE_SUM_CPP

#include "../segmenttree/binaryindexedtree.cpp"
#include "../../util/internal/packed_radix.cpp"

template<class T, class Coord = int>
class StaticRectangleAddRectangleSum {
    struct Update {
        Coord l, d, r, u;
        T w;
    };
    struct Query {
        Coord l, d, r, u;
        int id;
    };
    struct Coefficients {
        T w, xw, yw, xyw;
        Coefficients(int value = 0) : w(value), xw(value), yw(value), xyw(value) {}
        Coefficients& operator+=(const Coefficients& other) {
            w += other.w;
            xw += other.xw;
            yw += other.yw;
            xyw += other.xyw;
            return *this;
        }
    };

    vector<Update> updates;
    vector<Query> queries;
    int query_count = 0;

    template<bool X>
    vector<int> order() const {
        int size = 2 * (queries.size() + updates.size());
        auto enumerate = [&](auto emit) {
            int id = 0;
            auto append = [&](const auto& list) {
                for (const auto& r : list) {
                    emit(X ? r.l : r.d, id++);
                    emit(X ? r.r : r.u, id++);
                }
            };
            append(queries);
            append(updates);
        };
        vector<int> ids;
        ids.reserve(size);
        if constexpr (is_integral_v<Coord> && sizeof(Coord) <= 4) {
            vector<uint64_t> keys;
            keys.reserve(size);
            enumerate([&](Coord c, int id) {
                uint32_t key = uint32_t(c) ^ (is_signed_v<Coord> ? 1u << 31 : 0u);
                keys.push_back((uint64_t(key) << 32) | id);
            });
            if (size < 2048) sort(keys.begin(), keys.end());
            else {
                vector<uint64_t> scratch;
                packed_radix_detail::sort_by_high_word(keys, scratch);
            }
            for (uint64_t x : keys) ids.push_back(uint32_t(x));
        } else {
            vector<pair<Coord, int>> keys;
            keys.reserve(size);
            enumerate([&](Coord c, int id) { keys.emplace_back(c, id); });
            sort(keys.begin(), keys.end());
            for (const auto& x : keys) ids.push_back(x.second);
        }
        return ids;
    }

public:
    void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w) {
        if (l == r || d == u) return;
        updates.push_back({l, d, r, u, w});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        int id = query_count++;
        if (l == r || d == u) return;
        queries.push_back({l, d, r, u, id});
    }

    vector<T> solve() const {
        vector<T> ans(query_count, T(0));
        if (updates.empty() || queries.empty()) return ans;
        int split = 2 * queries.size();
        vector<int> rank(2 * (queries.size() + updates.size()));
        int m = 0;
        bool pending = false;
        for (int id : order<false>()) {
            if (id < split && pending) ++m;
            pending = id >= split;
            rank[id] = m;
        }

        if (m == 0) return ans;
        auto events = order<true>();
        BIT<Coefficients> bit(m);
        for (int id : events) {
            int d = rank[id & ~1], u = rank[id | 1];
            if (id >= split) {
                if (d == m) continue;
                const auto& p = updates[(id - split) / 2];
                Coefficients c;
                c.w = id & 1 ? -p.w : p.w;
                c.xw = T(id & 1 ? p.r : p.l) * c.w;
                if (d == u) {
                    T dy = T(p.d) - T(p.u);
                    c.yw = dy * c.w;
                    c.xyw = dy * c.xw;
                    c.w = T(0);
                    c.xw = T(0);
                    bit.add(d, c);
                    continue;
                }
                c.yw = T(p.d) * c.w;
                c.xyw = T(p.d) * c.xw;
                bit.add(d, c);
                if (u == m) continue;
                c.w = -c.w;
                c.xw = -c.xw;
                c.yw = T(p.u) * c.w;
                c.xyw = T(p.u) * c.xw;
                bit.add(u, c);
            } else {
                const auto& q = queries[id / 2];
                T x(id & 1 ? q.r : q.l);
                T value;
                if (d == u) {
                    auto c = bit.sum(d);
                    value = (T(q.u) - T(q.d)) * (x * c.w - c.xw);
                } else {
                    auto sum = [&](int pos, T y) {
                        auto c = bit.sum(pos);
                        return y * (x * c.w - c.xw) - (x * c.yw - c.xyw);
                    };
                    value = sum(u, T(q.u)) - sum(d, T(q.d));
                }
                if (id & 1) ans[q.id] += value;
                else ans[q.id] -= value;
            }
        }
        return ans;
    }
};

#endif

/**
 * @brief 静的な長方形加算・長方形和
 */
