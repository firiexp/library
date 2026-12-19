---
title: 特性多項式
documentation_of: //math/linear_algebra/characteristic_polynomial.cpp
---

## 説明
正方行列 $A$ の特性多項式 $\det(xI-A)$ を求める。

## できること
行列の次数を $N$ とする。

- `vector<T> characteristic_polynomial(vector<vector<T>> a)`
  特性多項式の係数を定数項から順に $N+1$ 要素で返す（最高次の係数は `1`）。時間 $O(N^3)$（三角行列なら $O(N^2)$）、領域 $O(N^2)$

## 使い方
`T` には非零要素で除算できる体の型（素数 mod の `modint` など）を使う。

```cpp
vector<vector<mint>> a = { {1, 2}, {3, 4} };
auto p = characteristic_polynomial(a); // {-2, -5, 1}
```

## 実装上の補足
相似変換で上 Hessenberg 形にしてから、先頭主小行列の特性多項式を順に計算する。
整数 $1,\ldots,N$ による除算を使わないため、標数が $N$ 以下の体にも対応する。
