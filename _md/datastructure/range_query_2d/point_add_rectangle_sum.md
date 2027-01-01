---
title: 点加算長方形和(Point Add Rectangle Sum)
documentation_of: //datastructure/range_query_2d/point_add_rectangle_sum.cpp
---

## 説明
点に重みを加える操作と、長方形内の重みの和を求めるクエリをまとめて処理する。

## できること
加算とクエリを合わせた操作数を $N$ とする。

- `PointAddRectangleSum<T, Coord = int> solver`
  空の操作列を作る。$O(1)$
- `void add_point(Coord x, Coord y, T w)`
  点 `(x, y)` に重み `w` を加える操作を登録する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  半開長方形 $[l,r) \times [d,u)$ の和クエリを登録する。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの答えを登録順に返す。時間 $O(N\log^2 N)$、追加領域 $O(N)$

## 使い方
重みの型 `T` には途中の和と差も収まる型を使う。座標の型 `Coord` は既定で `int`。
長方形の端点は $l \le r$、$d \le u$ を満たすように指定する。
点加算とクエリを実行したい順に登録する。`solve()` の後に操作を追加して再計算できる。

```cpp
PointAddRectangleSum<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_point(x, 2, 5);
solver.add_query(x, 0, x + 1, 3);
solver.add_point(x, 2, 7);
solver.add_query(x, 0, x + 1, 3);
auto sums = solver.solve();  // {5, 12}
```
