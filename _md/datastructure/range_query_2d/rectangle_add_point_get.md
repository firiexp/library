---
title: 長方形加算点取得(Rectangle Add Point Get)
documentation_of: //datastructure/range_query_2d/rectangle_add_point_get.cpp
---

## 説明
長方形内の全点に重みを加える操作と、指定した点の値を求めるクエリをまとめて処理する。

## できること
加算とクエリを合わせた操作数を $N$ とする。

- `RectangleAddPointGet<T, Coord = int> solver`
  空の操作列を作る。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  半開長方形 $[l,r) \times [d,u)$ に重み `w` を加える操作を登録する。償却 $O(1)$
- `void add_query(Coord x, Coord y)`
  点 `(x, y)` の値を取るクエリを登録する。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの答えを登録順に返す。時間 $O(N\log^2 N)$、追加領域 $O(N)$

## 使い方
重みの型 `T` には $-w$ と途中の和が収まる型を使う。座標の型 `Coord` は既定で `int`。
長方形の端点は $l \le r$、$d \le u$ を満たすように指定する。
長方形加算と点取得を実行したい順に登録する。`solve()` の後に操作を追加して再計算できる。

```cpp
RectangleAddPointGet<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_rectangle(x, 0, x + 3, 4, 5);
solver.add_query(x + 1, 2);
solver.add_query(x + 3, 2);
auto values = solver.solve();  // {5, 0}
```

## 実装上の補足
整数座標の範囲が狭く、操作数に対して格子が小さい場合は 2 次元 BIT を使う。先頭に加算が多く続くときは、最初の点取得までの加算を差分配列にまとめて BIT を構築する。
