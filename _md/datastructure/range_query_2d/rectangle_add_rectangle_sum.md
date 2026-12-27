---
title: 操作順に処理する長方形加算・長方形和
documentation_of: //datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp
---

## 説明
初期値がすべて 0 の格子で、長方形への加算と長方形内の総和を求めるクエリをオフラインで処理する。

## できること
登録した加算とクエリを合わせて $M$ 回とする。長方形は整数座標の半開区間 $[l,r) \times [d,u)$ で指定する。$l\le r$、$d\le u$ とする。

- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  長方形内の各点に `w` を加える操作を登録する。浮動小数点数の `w` には有限値を指定する。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  長方形内の総和を求めるクエリを登録する。空の長方形の総和は $0$ とする。償却 $O(1)$
- `vector<T> solve() const`
  各クエリの直前までの加算を反映した総和を、クエリの登録順に返す。すべての加算をクエリより先に登録した場合は $O(M\log M)$、一般には $O(M\log^2 M)$

## 使い方
`RectangleAddRectangleSum<T, Coord>` に操作を実行順に登録し、最後に `solve()` を呼ぶ。
座標型 `Coord` の既定値は `int`。`T` には各クエリの答えが収まる型を選ぶ。
`T` が 64 bit 以下の符号付き整数型か `__int128` なら、計算途中の積や和が `T` の範囲を超えてもよい。

浮動小数点数を使う場合は、座標の差と重みから計算する積や累積和が有限値に収まるようにする。
`T` が `float` なら途中の計算には `double` を使う。座標全体の広がりに比べて長方形の幅や高さが小さいと、桁落ちが起こることがある。

```cpp
RectangleAddRectangleSum<long long> ds;
ds.add_rectangle(0, 0, 2, 2, 2);
ds.add_query(0, 0, 2, 2);
ds.add_rectangle(0, 0, 2, 2, 3);
ds.add_query(0, 0, 2, 2);
auto ans = ds.solve();  // {8, 20}
```

## 実装上の補足
操作列を分割統治し、前半の加算が後半のクエリに与える寄与を走査線と Fenwick Tree で求める。
長方形の左右の辺を $x$ 座標の順に処理し、$y$ 軸上の区間ごとに総和を求めるための係数を管理する。
