---
title: 静的な長方形加算・長方形和
documentation_of: //datastructure/range_query_2d/static_rectangle_add_rectangle_sum.cpp
---

## 説明
長方形範囲に値を加算した後、指定した長方形内の総和をまとめて求める。
各更新では範囲内のすべての単位セルに `w` ずつ加算する。

## できること
更新数を $N$、クエリ数を $Q$ とする。長方形の端点は `l <= r`、`d <= u` を満たすものとする。座標と重みは負でもよい。
`int` が32ビットのとき、更新とクエリのうち面積が正の長方形は合計 $2^{30}$ 個未満とする。

- `StaticRectangleAddRectangleSum<T, Coord = int> solver`
  更新とクエリが未登録の状態で作る。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w)`
  半開長方形 $[l,r)\times[d,u)$ 内のすべての単位セルに `w` を加算する。面積が $0$ なら何もしない。償却 $O(1)$
- `void add_query(Coord l, Coord d, Coord r, Coord u)`
  半開長方形 $[l,r)\times[d,u)$ の総和を求めるクエリを登録する。面積が $0$ なら答えは `0`。償却 $O(1)$
- `vector<T> solve() const`
  すべての更新を反映し、クエリの登録順に答えを返す。追加領域 $O(N+Q)$
  - 更新とクエリのどちらかに面積が正の長方形がなければ $O(Q)$
  - 両方にあり、面積が正の長方形が合計1024個以上で `Coord` が32ビット以下の整数型なら $O((N+Q)\log\min(N,Q))$
  - その他の場合は $O((N+Q)\log(N+Q))$

## 使い方
座標型 `Coord` の既定は `int`。大小と等値を比較できる型を使う。`long long` を指定すれば、64 ビット整数の端点をそのまま渡せる。

重みと答えの型 `T` には、座標と $0$ からの変換、加減算、符号反転、乗算が必要。
整数和を求めるには、座標と重みの積 $xyw$ や係数の累積和など、計算途中の値も収まる型（`long long` や `__int128`）を選ぶ。剰余を求める場合は `modint` を使える。

```cpp
StaticRectangleAddRectangleSum<__int128, long long> solver;
long long n = 1'000'000'000'000'000'000LL;
solver.add_rectangle(-n, 0, n, n, 3);
solver.add_query(0, 0, n, n);
auto sums = solver.solve();  // {3 * (__int128)n * n}
```

## 実装上の補足
左右の辺を $x$ 座標の昇順に走査し、係数 $(w,xw,yw,xyw)$ を BIT で集計する。
更新の上下端はクエリの上下端で区切った $y$ 軸上の区間ごとにまとめる。
