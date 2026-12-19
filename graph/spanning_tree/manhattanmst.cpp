#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_MANHATTANMST_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_MANHATTANMST_CPP

#include "../../datastructure/unionfind/unionfind.cpp"

namespace manhattan_mst_detail {
template<class Key, class Value>
void order(vector<pair<Key, Value>>& a) {
    int n = a.size();
    if (n <= 1) return;
    if constexpr (is_integral_v<Key> && sizeof(Key) <= 8) {
        if (n >= 512) {
            using U = conditional_t<(sizeof(Key) <= 4), unsigned, unsigned long long>;
            Key lo = a[0].first, hi = lo;
            bool sorted = true;
            for (int i = 1; i < n; ++i) {
                lo = min(lo, a[i].first);
                hi = max(hi, a[i].first);
                sorted &= a[i - 1].first <= a[i].first;
            }
            if (sorted) return;
            vector<pair<Key, Value>> tmp(n);
            U span = U(hi) - U(lo);
            for (int shift = 0; span; shift += 11, span >>= 11) {
                auto digit = [&](Key x) { return ((U(x) - U(lo)) >> shift) & 2047; };
                int pos[2049] = {};
                for (const auto &x : a) ++pos[digit(x.first) + 1];
                if (pos[1] == n) continue;
                for (int i = 1; i < 2048; ++i) pos[i] += pos[i - 1];
                for (const auto &x : a) tmp[pos[digit(x.first)]++] = x;
                a.swap(tmp);
            }
            return;
        }
    }
    stable_sort(a.begin(), a.end(), [](const auto &x, const auto &y) { return x.first < y.first; });
}
}

template<typename T>
vector<pair<int, int>> manhattan_mst(const vector<T> &xs, const vector<T> &ys) {
    int n = xs.size();
    auto order_by = [&](auto key) {
        vector<pair<decltype(key(0)), int>> keys;
        keys.reserve(n);
        for (int i = 0; i < n; ++i) keys.emplace_back(key(i), i);
        manhattan_mst_detail::order(keys);
        vector<int> order(n);
        for (int i = 0; i < n; ++i) order[i] = keys[i].second;
        return order;
    };
    auto ranks = [&](const vector<int> &order) {
        vector<int> rank(n);
        for (int i = 0; i < n; ++i) rank[order[i]] = i;
        return rank;
    };

    auto x_rank = ranks(order_by([&](int i) -> T { return xs[i]; }));
    auto y_rank = ranks(order_by([&](int i) -> T { return ys[i]; }));
    auto sum_order = order_by([&](int i) { return xs[i] + ys[i]; });
    auto diff_order = order_by([&](int i) { return xs[i] - ys[i]; });
    vector<int> bit(size_t(n) + 1);
    vector<pair<int, int>> edges;
    edges.reserve(size_t(n) * 4);
    auto sweep = [&](const vector<int> &order, const vector<int> &axis_rank,
                     const vector<int> &cost_order) {
        auto cost_rank = ranks(cost_order);
        fill(bit.begin(), bit.end(), n);
        for (int i : order) {
            int pos = n - axis_rank[i], best = n;
            for (int j = pos; j > 0; j -= j & -j) best = min(best, bit[j]);
            if (best < n) edges.emplace_back(i, cost_order[best]);
            int cost = cost_rank[i];
            for (size_t j = pos; j < bit.size() && cost < bit[j]; j += j & -j) bit[j] = cost;
        }
    };

    sweep(sum_order, x_rank, diff_order);
    reverse(diff_order.begin(), diff_order.end());
    sweep(sum_order, y_rank, diff_order);
    sweep(diff_order, y_rank, sum_order);
    reverse(sum_order.begin(), sum_order.end());
    for (int &x : x_rank) x = n - 1 - x;
    sweep(diff_order, x_rank, sum_order);
    return edges;
}

template<class Cost = long long, class T>
pair<Cost, vector<pair<int, int>>> manhattan_mst_tree(const vector<T> &xs, const vector<T> &ys) {
    int n = xs.size();
    static_assert(!is_unsigned_v<Cost>);
    using Weight = conditional_t<is_integral_v<T> && sizeof(T) <= 4, unsigned, Cost>;
    vector<pair<Weight, pair<int, int>>> edges;
    edges.reserve(size_t(n) * 4);
    for (auto [u, v] : manhattan_mst(xs, ys)) {
        Cost dx = Cost(xs[u]) - Cost(xs[v]), dy = Cost(ys[u]) - Cost(ys[v]);
        Cost w = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        edges.push_back({Weight(w), {u, v}});
    }
    manhattan_mst_detail::order(edges);
    UnionFind uf(n);
    vector<pair<int, int>> tree;
    if (n) tree.reserve(n - 1);
    Cost total = 0;
    for (auto [w, e] : edges) {
        if (!uf.unite(e.first, e.second)) continue;
        total += w;
        tree.push_back(e);
        if (uf.count() == 1) break;
    }
    return {total, move(tree)};
}

#endif

/**
 * @brief マンハッタンMST(Manhattan MST)
 */
