---
title: 疎行列の行リスト表現
documentation_of: //math/linear_algebra/sparse_matrix.cpp
---

## 説明
疎行列の各行を列番号と値の組の列で表す。
`sparse_matrix_determinant`、`sparse_matrix_minimal_polynomial`、`sparse_matrix_pow_apply` に渡せる。

## 使い方
`SparseMatrix<T>` は `vector<vector<pair<int, T>>>` の別名。
$N$ 次正方行列なら `SparseMatrix<T> a(N)` を用意し、`a[i]` に第 $i$ 行の `(列番号, 値)` を追加する。
列番号は $0$ 以上 $N$ 未満とする。同じ位置に複数の値を入れると、その和を要素とする。

```cpp
SparseMatrix<mint> a(3);
a[0].emplace_back(0, 2);
a[0].emplace_back(1, 3);
a[1].emplace_back(2, 4);
a[2].emplace_back(0, 1);
```

## 実装上の補足
内部関数 `wiedemann_detail::dot` は行列とベクトルの積や乱択による射影で使う内積を求める。
