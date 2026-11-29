---
title: 点加算長方形和(Point Add Rectangle Sum)
documentation_of: //datastructure/range_query_2d/point_add_rectangle_sum.cpp
---

## 説明
点追加と長方形和クエリをまとめて処理する。
全追加点を先に集めて、座標圧縮済みの 2 次元 BIT をオフライン構築する。

## できること
加算の総数を $P$、クエリ数を $Q$ とする。

- `PointAddRectangleSum<T, Coord = int> solver`
  空の solver を作る。$O(1)$
- `void add_point(Coord x, Coord y, T w)`
  点 `(x, y)` に重み `w` を追加する操作を積む。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  半開長方形 `[l, r) x [d, u)` の和クエリを積む。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの答えを登録順に返す。最初のクエリより前に追加した点は初期値としてまとめて構築する。構築 $O(P\log P)$、以降の加算とクエリは各 $O(\log^2 P)$、追加領域 $O(P\log P+Q)$

## 使い方
重みの型を `T`、座標の型を `Coord` で指定する。`Coord` の既定は `int`。
初期点に続けて、点加算とクエリを実行したい順に登録する。`solve()` の後に操作を追加して再計算できる。

```cpp
PointAddRectangleSum<long long, long long> solver;
long long x = 3'000'000'000LL;
solver.add_point(x, 2, 5);
solver.add_query(x, 0, x + 1, 3);
solver.add_point(x, 2, 7);
solver.add_query(x, 0, x + 1, 3);
auto sums = solver.solve();  // {5, 12}
```

## 実装上の補足
`FenwickTree2D` で登録座標を重複排除し、全体を $y$ 順に並べて外側 BIT の各ノードに $y$ 座標列を配る。
浮動小数点数の初期重みをまとめて加算すると、登録順に加算した場合と丸めの結果が異なることがある。
