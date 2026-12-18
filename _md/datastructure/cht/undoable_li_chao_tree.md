---
title: 直線の追加を取り消せる Li Chao Tree
documentation_of: //datastructure/cht/undoable_li_chao_tree.cpp
---

## 説明
登録した座標で直線の最適値と ID を求める。直線の追加を取り消せるため、木の分岐ごとに候補が変わる DP に使える。
`get_max = false` (既定値) で最小値を求める。`true` なら最大値を求める。

## できること
登録する座標数を $K$ とする。

- `UndoableLiChaoTree<T, get_max> tree(xs)`
  配列 `xs` の座標を登録する。重複は内部で除く。$O(K\log K)$
- `int add_line(T a, T b, int id = -1)`
  直線 $y=ax+b$ を追加し、ID を返す。償却 $O(\log K)$
- `T query(T x) const`
  $x$ での最適値を返す。有効な直線がなければ `INF<T>`（最大値版は `-INF<T>`）を返す。$O(\log K)$
- `pair<T, int> query_with_id(T x) const`
  `query(x)` の返り値と直線の ID を組にして返す。同値なら最小の ID を選ぶ。有効な直線がなければ ID は `-1`。$O(\log K)$
- `Snapshot snapshot() const`
  履歴の位置と次の通し番号を保存して返す。$O(1)$
- `void rollback(Snapshot state)`
  直線集合と通し番号を保存時の状態に戻す。戻す履歴件数に比例する。

履歴の最大件数を $H$ とすると、使用領域は $O(K+H)$。

## 使い方
`id` を省略すると、追加順に 0 始まりの通し番号を割り当てる（`id` を指定した追加も数える）。
未登録の座標では、有効な直線がない場合と同じ値を返す。
`T` には `long long` や `__int128` を使う。

```cpp
UndoableLiChaoTree<long long> tree({-2, 0, 3});
tree.add_line(2, 1, 10);
auto state = tree.snapshot();
tree.add_line(-1, 0, 4);
auto best = tree.query_with_id(3);      // best == {-3, 4}
tree.rollback(state);
auto restored = tree.query_with_id(3);  // restored == {7, 10}
```

`snapshot()` は入れ子にできる。`rollback()` 後に別の直線を追加した場合、取り消した側の `Snapshot` は再利用しない。

直線の有効期間が半開区間 `[l, r)` で分かっている場合は、`OfflineTimeIntervals` と組み合わせられる。

```cpp
OfflineTimeIntervals times(2);
times.add_interval(0, 1, 0);
vector<pair<long long, long long>> lines{ {2, 1} };
vector<long long> query_x{0, 3};
UndoableLiChaoTree<long long> tree(query_x);
vector<pair<long long, int>> answers(2);
times.run([&] { return tree.snapshot(); },
    [&](int id) {
        auto [a, b] = lines[id];
        tree.add_line(a, b, id);
    },
    [&](auto state) { tree.rollback(state); },
    [&](int t) { answers[t] = tree.query_with_id(query_x[t]); });
```
