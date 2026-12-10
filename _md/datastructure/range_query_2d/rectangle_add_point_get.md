---
title: 長方形加算点取得(Rectangle Add Point Get)
documentation_of: //datastructure/range_query_2d/rectangle_add_point_get.cpp
---

## 説明
長方形加算と点取得をまとめて処理する。

## できること
加算とクエリを合わせた操作数を $N$ とする。

- `RectangleAddPointGet<T, Coord = int> solver`
  空の solver を作る。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  半開長方形 `[l, r) x [d, u)` に重み `w` を加える操作を積む。償却 $O(1)$
- `void add_query(Coord x, Coord y)`
  点 `(x, y)` の値を取るクエリを積む。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの答えを登録順に返す。時間 $O(N\log^2 N)$、追加領域 $O(N)$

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
