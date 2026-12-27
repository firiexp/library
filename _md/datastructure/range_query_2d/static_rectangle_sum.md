---
title: 静的長方形和(Static Rectangle Sum)
documentation_of: //datastructure/range_query_2d/static_rectangle_sum.cpp
---

## 説明
静的な重み付き点集合に対し、複数の長方形に含まれる点の重みの総和をまとめて求める。

## できること
点数を $N$、クエリ数を $Q$ とする。

- `StaticRectangleSum<T, Coord = int> solver`
  空の状態で初期化する。$O(1)$
- `void add_point(Coord x, Coord y, T w)`
  点 `(x, y)` に重み `w` を追加する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  `l <= r`、`d <= u` とし、半開長方形 $[l, r) \times [d, u)$ のクエリを追加する。償却 $O(1)$
- `vector<T> solve() const`
  登録済みの点とクエリから、クエリ登録順に重み和を返す。$O((N + Q)\log N)$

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

他の2次元クエリ・区間統計との使い分けは[2次元クエリ・区間統計の選び方](../../guides/range_2d_and_statistics_guide.html)を参照。

## 実装上の補足
点の座標を軸ごとに圧縮し、$x$ 座標の昇順に平面走査しながら $y$ 軸の区間和を BIT で求める。
`solve()` は内部状態を変更しないため、点やクエリを追加しながら複数回呼べる。
