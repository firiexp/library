---
title: 静的長方形和(Static Rectangle Sum)
documentation_of: //datastructure/range_query_2d/static_rectangle_sum.cpp
---

## 説明
静的な重み付き点集合に対し、複数の長方形に含まれる点の重みの総和をまとめて求める。

## できること
点数を $N$、クエリ数を $Q$ とし、$N + 2Q$ が `int` に収まる範囲で使う。

- `StaticRectangleSum<T, Coord = int> solver`
  空の状態で初期化する。$O(1)$
- `void add_point(Coord x, Coord y, T w)`
  点 `(x, y)` に重み `w` を追加する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  `l <= r`、`d <= u` とし、半開長方形 $[l, r) \times [d, u)$ のクエリを追加する。償却 $O(1)$
- `vector<T> solve() const`
  各長方形に含まれる点の重みの総和をクエリの登録順に返す。時間 $O((N+Q)\log(2+\min(N,Q)))$、領域 $O(N+Q)$

## 使い方
重みの型 `T` には `+=` と二項 `-` が使える可換群を指定し、`T{}` が単位元になるようにする。
途中の和と差も `T` に収まるようにする。
座標型 `Coord` の既定は `int` で、比較には `<` を使う。

```cpp
StaticRectangleSum<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_point(-x, 2, 5);
solver.add_point(x, 2, 7);
solver.add_query(-x, 0, x, 3);
auto sums = solver.solve();  // {5}
```

他の2次元クエリ・区間統計との使い分けは[2次元クエリ・区間統計の選び方](../../guides/range_2d_and_statistics_guide.html)を参照。

## 実装上の補足
各軸で、点の座標 $N$ 個と区間の端点 $2Q$ 個のうち、個数が少ない方を座標圧縮する。
点と長方形の左右の辺を $x$ 座標の昇順に並べ、同じ座標では辺を先に処理する。
各辺で $y$ 軸の区間和を求めるときは、区間の両端から BIT を同時にたどる。
`solve()` は内部状態を変更しないため、点やクエリを追加しながら複数回呼べる。
