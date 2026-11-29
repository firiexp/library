---
title: 静的な長方形加算・長方形和
documentation_of: //datastructure/range_query_2d/static_rectangle_add_rectangle_sum.cpp
---

## 説明
長方形範囲に値を加算した後、指定した長方形内の総和をまとめて求める。
各更新では範囲内のすべての単位セルに `w` ずつ加算する。

## できること
更新数を $N$、クエリ数を $Q$ とする。長方形の端点は `l <= r`、`d <= u` を満たすものとする。座標と重みは負でもよい。

- `StaticRectangleAddRectangleSum<T, Coord = int> solver`
  空の solver を作る。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  半開長方形 $[l,r)\times[d,u)$ 内のすべての単位セルに `w` を加算する。面積が $0$ なら何もしない。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  半開長方形 $[l,r)\times[d,u)$ の総和を求めるクエリを登録する。面積が $0$ なら答えは `0`。償却 $O(1)$
- `vector<T> solve() const`
  登録されたすべての更新を反映し、クエリの登録順に答えを返す。時間 $O((N+Q)\log(N+Q))$、追加領域 $O(N+Q)$

## 使い方
座標型 `Coord` の既定は `int`。`long long` を指定すれば、64 ビット整数の端点をそのまま渡せる。

座標を重みの型 `T` に変換してから積を計算する。整数和を求めるには、座標の積 $xy$ や重み $w$ を掛けた $xyw$、これらを足し引きする途中の値まで収まる型（`long long` や `__int128`）を選ぶ。剰余を求める場合は `modint` を使える。

```cpp
StaticRectangleAddRectangleSum<__int128, long long> solver;
long long n = 1'000'000'000'000'000'000LL;
solver.add_rectangle(-n, 0, n, n, 3);
solver.add_query(0, 0, n, n);
auto sums = solver.solve();  // {3 * (__int128)n * n}
```

## 実装上の補足
更新の4隅を符号付きの点に分解し、$x$ 座標の順に走査する。
各点 $(a,b,w)$ の係数 $(w,wa,wb,wab)$ を BIT にまとめて持ち、長方形の総和を求める。
