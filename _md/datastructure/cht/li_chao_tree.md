---
title: Li Chao Tree
documentation_of: //datastructure/cht/li_chao_tree.cpp
---

## 説明
直線と線分を追加し、指定した座標での最適値と直線の ID を求める。
`get_max = false`（既定値） で最小値を求める。`true` なら最大値を求める。

## できること
`LiChaoTree`（オフライン版）はクエリ座標を事前に登録して使う。登録する配列の長さを $N$ とする。
`OnlineLiChaoTree`（オンライン版）は整数区間 `[low, high)` 上で座標の事前登録なしに使える。区間長を $C$ とする。
どちらも、直線や線分が有効な座標で $ax$ と $ax+b$ が `T` に収まることを前提とする。`add_line` と `add_segment` は合わせて `INT_MAX` 回まで呼べる。

- `LiChaoTree<T, get_max> tree(xs)`
  配列 `xs` の座標を登録する。`xs` の長さは `INT_MAX` 以下、異なる座標の数は `INT_MAX / 2 + 1` 以下とする。64 ビット以下の整数型なら $O(N)$、その他は $O(N\log N)$
- `OnlineLiChaoTree<T, get_max> tree(low, high)`
  `low < high` を満たす整数区間 `[low, high)` を指定する。追加操作で作る節点数の上限は `INT_MAX`。$O(1)$
- `int add_line(T a, T b, int id = -1)`
  直線 $y=ax+b$ を追加し、ID を返す。`id` は `-1` または非負の整数とする。オフライン版 $O(\log N)$、オンライン版は償却 $O(\log C)$
- `int add_segment(T a, T b, T l, T r, int id = -1)`
  区間 $[l,r)$ で有効な直線 $y=ax+b$ を追加し、ID を返す。`id` は `-1` または非負の整数とする。オフライン版 $O(\log^2 N)$、オンライン版は償却 $O(\log^2 C)$
- `T query(T x) const`
  $x$ での最適値を返す。オフライン版で $x$ が未登録の場合や、有効な直線がない場合は `INF<T>`（最大値版は `-INF<T>`）を返す。オンライン版では `low <= x < high` とする。オフライン版 $O(\log N)$、オンライン版 $O(\log C)$
- `pair<T, int> query_with_id(T x) const`
  `query(x)` の返り値と直線の ID を組にして返す。同値なら最小の ID を選ぶ。オフライン版で $x$ が未登録の場合や、有効な直線がない場合は ID が `-1` になる。オンライン版では `low <= x < high` とする。オフライン版 $O(\log N)$、オンライン版 $O(\log C)$

## 使い方
`id` を省略すると、追加順に 0 始まりの通し番号を割り当てる（`id` を指定した追加や空区間への追加も数え、直線と線分で共有する）。

```cpp
LiChaoTree<long long> tree({0, 2, 5});
tree.add_line(3, 1);
tree.add_segment(-1, 6, 0, 3);
auto [val, id] = tree.query_with_id(2);  // val = 4, id = 1
```

他の CHT・凸最適化との使い分けは[CHT・凸最適化の選び方](../../guides/convex_optimization_guide.html)を参照。

## 実装上の補足
オフライン版は座標圧縮に `CoordinateCompression` を使う。線分の有効範囲を大きな区間から順に分け、親にある直線に勝てない範囲を省く。
オンライン版は、各節点が扱う区間の一部だけを覆う線分を節点ごとに 1 本まで保留する。次の線分を追加するときに必要な子だけを作り、左右の子にまたがる線分のデータを共有する。
保留中の線分が節点内で有効な範囲を調べる。新しい線分がその範囲を覆い、同値時の ID も含めてどの座標でも劣らなければ、保留中の線分を置き換える。どの節点からも参照されなくなった領域は再利用する。
標準の整数型では、`high - low` が `T` に収まらない区間も扱える。
