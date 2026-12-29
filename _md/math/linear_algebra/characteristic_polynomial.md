---
title: 特性多項式
documentation_of: //math/linear_algebra/characteristic_polynomial.cpp
---

## 説明
正方行列 $A$ の特性多項式 $\det(xI-A)$ を求める。

## できること
行列の次数を $N$ とする。

- `vector<T> characteristic_polynomial(vector<vector<T>> a)`
  特性多項式の係数を定数項から順に $N+1$ 要素で返す。最高次の係数は `1`。空行列なら `{1}` を返す。時間 $O(N^3)$（三角行列なら $O(N^2)$）、引数の行列を除く追加領域 $O(N)$

## 使い方
`T` には非零要素で除算できる体の型（素数 mod の `modint` など）を使う。
整数 $1,\ldots,N$ による除算は使わないため、標数が $N$ 以下の体にも対応する。
`const` でない行列を以後使わない場合は、`std::move` で渡すとコピーを省ける。

```cpp
vector<vector<mint>> a = { {1, 2}, {3, 4} };
auto p = characteristic_polynomial(std::move(a)); // {-2, -5, 1}
```

## 実装上の補足
小さな行列では、除算を使わずに係数を求める。
それ以外では、行列をブロック三角行列とみなして、対角ブロックごとに計算する。
相似変換で上 Hessenberg 形の列を順に求めながら、先頭主小行列の特性多項式を更新する。
計算に使い終えた行に、基底ベクトルの残りの成分と多項式の係数をまとめて格納する。
