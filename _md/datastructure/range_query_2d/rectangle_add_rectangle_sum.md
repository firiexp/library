---
title: 操作順に処理する長方形加算・長方形和
documentation_of: //datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp
---

## 説明
初期値がすべて 0 の格子で、長方形への加算と長方形内の総和を求めるクエリをオフラインで処理する。

## できること
登録した加算とクエリの合計を $M$ とする。長方形は整数座標の半開区間 $[l,r) \times [d,u)$ で指定する。

- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  長方形内の各点に `w` を加える操作を登録する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  長方形内の総和を求めるクエリを登録する。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの直前までの加算を反映した総和を、クエリの登録順に返す。$O(M\log^2 M)$

## 使い方
`RectangleAddRectangleSum<T, Coord>` に操作を実行順に登録し、最後に `solve()` を呼ぶ。
座標型 `Coord` の既定値は `int`。座標を `T` に変換してから積を取るため、`T` には座標同士と重みの積やその累積和も収まる型を選ぶ。

```cpp
RectangleAddRectangleSum<long long> ds;
ds.add_rectangle(0, 0, 2, 2, 2);
ds.add_query(0, 0, 2, 2);
ds.add_rectangle(0, 0, 2, 2, 3);
ds.add_query(0, 0, 2, 2);
auto ans = ds.solve();
```

`ans` は `{8, 20}` となる。
