#include "../segmenttree/binaryindexedtree.cpp"
#include "../../util/offline/mo.cpp"

template<class T>
vector<long long> static_range_inversions(const vector<T>& a, const vector<pair<int, int>>& ranges) {
    if (ranges.empty()) return {};
    int n = a.size();
    vector<int> rank(n);
    int kinds = 0;
    {
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
        for (int i = 0; i < n; ++i) {
            if (!i || a[order[i - 1]] < a[order[i]]) ++kinds;
            rank[order[i]] = kinds - 1;
        }
    }

    vector<Query> queries;
    queries.reserve(ranges.size());
    for (auto [l, r] : ranges) queries.emplace_back(l, r, (int)queries.size());
    BIT<int> bit(kinds);
    vector<long long> ans(ranges.size());
    long long inv = 0;
    int len = 0;
    auto change = [&](int i, int delta, bool left) {
        int x = rank[i];
        inv += delta * (left ? bit.sum(x) : len - bit.sum(x + 1));
        bit.add(x, delta);
        len += delta;
    };
    mo_solve(n, queries,
             [&](int i) { change(i, 1, true); },
             [&](int i) { change(i, 1, false); },
             [&](int i) { change(i, -1, true); },
             [&](int i) { change(i, -1, false); },
             [&](int id) { ans[id] = inv; });
    return ans;
}

/**
 * @brief 静的区間の転倒数
 */
