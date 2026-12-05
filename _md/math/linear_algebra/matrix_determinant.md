---
title: 行列式(Matrix Determinant)
documentation_of: //math/linear_algebra/matrix_determinant.cpp
---

## 説明
体 `T` 上の正方行列の行列式を Gauss 消去で求める。modint を使う場合は素数を法とする。

## できること
- `T matrix_determinant(vector<vector<T>> A)`
  正方行列 `A` の行列式を返す。特異行列なら `0`、空行列なら `1`。行列の次数を $N$ として $O(N^3)$

## 使い方
`matrix_determinant(A)` は `vector<vector<T>>` の要素から型を推論する。
