---
title: Li Chao Tree
documentation_of: //datastructure/cht/li_chao_tree.cpp
---

## 説明
直線と線分を追加し、指定した座標での最適値と直線の ID を求める。
`get_max = false` (既定値) で最小値を求める。`true` なら最大値を求める。

## できること
`LiChaoTree`（オフライン版）はクエリ座標を事前に登録して使う。登録座標数を $N$ とする。
`OnlineLiChaoTree`（オンライン版）は整数区間 `[low, high)` 上で座標の事前登録なしに使える。区間長を $C$ とする。

- `LiChaoTree<T, get_max> tree(xs)`
  配列 `xs` の座標を登録する。64ビット以下の整数型なら $O(N)$、その他は $O(N\log N)$
- `OnlineLiChaoTree<T, get_max> tree(low, high)`
  整数区間 `[low, high)` を扱う。$O(1)$
- `int add_line(T a, T b, int id = -1)`
  直線 $y=ax+b$ を追加し、ID を返す。オフライン版 $O(\log N)$、オンライン版は償却 $O(\log C)$
- `int add_segment(T a, T b, T l, T r, int id = -1)`
  区間 $[l,r)$ で有効な直線 $y=ax+b$ を追加し、ID を返す。オフライン版 $O(\log^2 N)$、オンライン版は償却 $O(\log^2 C)$
- `T query(T x) const`
  $x$ での最適値を返す。有効な直線がなければ `INF<T>`（最大値版は `-INF<T>`）を返す。オフライン版 $O(\log N)$、オンライン版 $O(\log C)$
- `pair<T, int> query_with_id(T x) const`
  `query(x)` の返り値と直線の ID を組にして返す。同値なら最小の ID を選ぶ。有効な直線がなければ ID は `-1`。オフライン版 $O(\log N)$、オンライン版 $O(\log C)$

## 使い方
`id` を省略すると、追加順に 0 始まりの通し番号を割り当てる（`id` を指定した追加や空区間への追加も数え、直線と線分で共有する）。
オフライン版の未登録座標では、有効な直線がない場合と同じ値を返す。

```cpp
LiChaoTree<long long> tree({0, 2, 5});
tree.add_line(3, 1);
tree.add_segment(-1, 6, 0, 3);
auto [val, id] = tree.query_with_id(2);  // val = 4, id = 1
```

他の CHT・凸最適化との使い分けは[CHT・凸最適化の選び方](../../guides/convex_optimization_guide.html)を参照。

## 実装上の補足
オンライン版は整数区間 `[low, high)`（`low < high` かつ `high - low` が `T` に収まる）を扱う。クエリ座標は `[low, high)` 内とする。
