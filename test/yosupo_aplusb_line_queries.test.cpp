#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;

#include "../datastructure/cht/dynamic_cht.cpp"
#include "../datastructure/cht/monotoniccht.cpp"
#include "../datastructure/cht/li_chao_tree.cpp"
#include "../datastructure/cht/undoable_li_chao_tree.cpp"

template<bool get_max>
void check() {
    using T = long long;
    mt19937 rng(751);
    vector<T> xs{-2, -1, 0, 1, 2};
    DynamicCHT<double, get_max> floating;
    double empty = get_max ? -INF<double> : INF<double>;
    assert(floating.query_with_id(0) == make_pair(empty, -1));
    floating.add_line(0, empty * 1.5, 8);
    assert(floating.query_with_id(0) == make_pair(empty * 1.5, 8));
    for (int trial = 0; trial < 100; ++trial) {
        MonotonicCHT<T, get_max> mono;
        DynamicCHT<T, get_max> dyn;
        LiChaoTree<T, get_max> offline(xs);
        OnlineLiChaoTree<T, get_max> online(-2, 3);
        UndoableLiChaoTree<T, get_max> undo(xs);
        vector<tuple<T, T, int>> lines;
        for (int i = 0; i < 40; ++i) {
            for (T x : xs) {
                T best = INF<T>;
                set<int> ids;
                for (auto [a, b, id] : lines) {
                    T y = (get_max ? -1 : 1) * (a * x + b);
                    if (ids.empty() || y < best) ids.clear(), best = y;
                    if (y == best) ids.insert(id);
                }
                auto verify = [&](const auto &tree, bool smallest) {
                    T y = get_max ? -best : best;
                    assert(tree.query(x) == y);
                    auto ans = tree.query_with_id(x);
                    assert((ans.second == -1) == ids.empty());
                    assert(ans.first == y);
                    if (ids.empty()) return;
                    assert(ids.count(ans.second));
                    if (smallest) assert(ans.second == *ids.begin());
                };
                verify(mono, false);
                verify(dyn, false);
                verify(offline, true);
                verify(online, true);
                verify(undo, true);
            }
            T a = i / 4 - 5, b = int(rng() % 7) - 3;
            if (trial == 0 && i < 2) a = -5, b = (get_max ? -1 : 1) * (INF<T> + 100);
            int id = i % 2 ? i : 100 - i;
            auto add = [&](auto &tree) {
                int actual = i % 2 ? tree.add_line(a, b) : tree.add_line(a, b, id);
                assert(actual == id);
            };
            add(mono);
            add(dyn);
            add(offline);
            add(online);
            auto state = undo.snapshot();
            undo.add_line(a, b);
            undo.add_line(a, b);
            undo.rollback(state);
            add(undo);
            lines.emplace_back(a, b, id);
        }
        auto segments = [](auto &tree) {
            for (int id : {7, 2}) tree.add_segment(1, 1, -2, 2, id);
            for (int x = -2; x < 2; ++x) assert(tree.query_with_id(x) == make_pair(T(x + 1), 2));
            assert(tree.query_with_id(2).second == -1);
        };
        LiChaoTree<T, get_max> a(xs);
        OnlineLiChaoTree<T, get_max> b(-2, 3);
        segments(a);
        segments(b);
    }
}

int main() {
    check<false>();
    check<true>();
}
