---
title: 逆行列(Inverse Matrix)
documentation_of: //math/linear_algebra/inverse_matrix.cpp
---

## 説明
正方行列の逆行列を掃き出し法で求める。`modint` を使う場合は法を素数とする。

## できること
- `vector<vector<T>> inverse_matrix(const vector<vector<T>>& A)`
  正方行列 `A` の逆行列を返す。特異行列と空行列には空行列を返す。行列の次数を $N$ として $O(N^3)$

## 使い方
`A` を `vector<vector<T>>` で渡す。

```cpp
vector<vector<mint>> A = { {1, 2}, {3, 5} };
auto inv = inverse_matrix(A);  // A * inv == I
```

## 実装上の補足
入力をコピーした $N\times N$ 行列をその場で逆行列に変換する。
交換した行番号の組だけを $O(N)$ 領域に記録する。最後に各行で、記録を逆順にたどって対応する列を入れ替える。
