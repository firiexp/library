---
title: 長方形加算点取得(Rectangle Add Point Get)
documentation_of: //datastructure/range_query_2d/rectangle_add_point_get.cpp
---

## 説明
長方形加算と点取得をまとめて処理する。
長方形の端点を座標圧縮した 2 次元 BIT で、操作を登録順に処理する。

## できること
長方形数を $R$、クエリ数を $Q$ とする。

- `RectangleAddPointGet<T, Coord = int> solver`
  空の solver を作る。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  半開長方形 `[l, r) x [d, u)` に重み `w` を加える操作を積む。償却 $O(1)$
- `void add_query(Coord x, Coord y)`
  点 `(x, y)` の値を取るクエリを積む。償却 $O(1)$
- `vector<T> solve() const`
  追加順に各クエリの答えを返す。全体の時間は $O((R+Q)\log^2 R)$、追加領域は $O((R+Q)\log R)$

## 使い方
重みの型を `T`、座標の型を `Coord` で指定する。`Coord` の既定は `int`。
長方形加算と点取得を実行したい順に登録する。

```cpp
RectangleAddPointGet<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_rectangle(x, 0, x + 3, 4, 5);
solver.add_query(x + 1, 2);
solver.add_query(x + 3, 2);
auto values = solver.solve();  // {5, 0}
```

## 実装上の補足
$x$ 座標の圧縮には長方形の左右端だけを使う。各行には $y$ 座標を昇順に入れ、同じ値は一度だけ残す。
