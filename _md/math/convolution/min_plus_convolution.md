---
title: min-plus畳み込み(Min-Plus Convolution)
documentation_of: //math/convolution/min_plus_convolution.cpp
---

## 説明
少なくとも一方が凸列のとき、2 列の min-plus 畳み込みを線形時間で求める。
凸列とは、隣り合う要素の差 $a_{i+1}-a_i$ が単調非減少の列をいう。
最小値を取る添字も必要な場合は `min_plus_convolution_argmin.cpp` を使う。

## できること
列 `a`, `b` の長さをそれぞれ $N,M$ とする。
どの関数も $c_k = \min_{i+j=k}(a_i+b_j)$ を並べた長さ $N+M-1$ の列を返す。
一方でも空なら空配列を返す。

- `vector<T> min_plus_convolution_arbitrary_convex(const vector<T>& a, const vector<T>& b)`
  `a` を任意列、`b` を凸列として計算する。$O(N+M)$
- `vector<T> min_plus_convolution_convex_arbitrary(const vector<T>& a, const vector<T>& b)`
  `a` を凸列、`b` を任意列として計算する。$O(N+M)$
- `vector<T> min_plus_convolution_convex_convex(const vector<T>& a, const vector<T>& b)`
  両方を凸列として計算する。$O(N+M)$

## 使い方
要素型 `T` には加算と大小比較ができる型を使い、要素は有限の値とする。
各組の和 `a[i] + b[j]` が `T` に、結果の長さが `int` に収まる必要がある。

```cpp
vector<long long> a = {3, 1, 4};
vector<long long> b = {0, 1, 3, 6};
auto c = min_plus_convolution_arbitrary_convex(a, b);  // {3, 1, 2, 4, 7, 10}
```

## 実装上の補足
`b` が凸列なら、$k$ が増えるにつれて最小値を取る最小の $i$ は単調非減少となる。
候補を絞った後、一部の $k$ で SMAWK を使って最小値を取る添字を求める。
その間の区間では、両端で選んだ添字を使って探索範囲を絞る。
両方が凸列なら、隣接差分を小さい順に併合する。
