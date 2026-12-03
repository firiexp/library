---
title: 静的長方形和(Static Rectangle Sum)
documentation_of: //datastructure/range_query_2d/static_rectangle_sum.cpp
---

## 説明
静的な重み付き点集合に対して、長方形内の重み和をまとめて処理する。

## できること
点数を $N$、クエリ数を $Q$ とする。

- `StaticRectangleSum<T, Coord = int> solver`
  空の solver を作る。$O(1)$
- `void add_point(Coord x, Coord y, T w)`
  点 `(x, y)` に重み `w` を追加する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  `l <= r`、`d <= u` とし、半開長方形 `[l, r) x [d, u)` のクエリを追加する。償却 $O(1)$
- `vector<T> solve() const`
  登録したすべての点を反映し、クエリの登録順に重み和を返す。時間 $O((N+Q)\log(N+Q))$、作業領域 $O(N+Q)$

## 使い方
重みの型 `T` には `+=` と二項 `-` が使える可換群を指定し、`T{}` と `T(0)` が単位元になるようにする。
座標型 `Coord` の既定は `int`。

```cpp
StaticRectangleSum<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_point(-x, 2, 5);
solver.add_point(x, 2, 7);
solver.add_query(-x, 0, x, 3);
auto sums = solver.solve();  // {5}
```

## 実装上の補足
点の $y$ 座標を圧縮し、各クエリを $x < r$ と $x < l$ の累積和の差に分ける。`solve()` を呼ぶたびに全登録内容から計算する。
