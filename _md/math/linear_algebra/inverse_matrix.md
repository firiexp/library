---
title: 逆行列(Inverse Matrix)
documentation_of: //math/linear_algebra/inverse_matrix.cpp
---

## 説明
正方行列の逆行列を Gauss-Jordan 消去で求める。modint を使う場合は素数を mod とする。

## できること
- `vector<vector<T>> inverse_matrix(const vector<vector<T>>& A)`
  正方行列 `A` の逆行列を返す。存在しなければ空行列を返す。行列の次数を $N$ として $O(N^3)$

## 使い方
`A` を `vector<vector<T>>` で渡す。
空行列に対しては空行列を返す。

## 実装上の補足
入力をコピーした $N\times N$ 行列をその場で逆行列に変換する。
行交換の履歴を $O(N)$ 領域に保持し、最後に逆順の列交換で戻す。
