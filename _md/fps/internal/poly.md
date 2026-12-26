---
title: 多項式の基本演算
documentation_of: //fps/internal/poly.cpp
---

## 説明
`nth_term` や `sparse_matrix_pow_apply` が使う `poly` の定義。多項式の四則演算や形式的冪級数の逆元を扱う。

`poly` の `log`、`exp`、`pow`、`sqrt` を使う場合は `fps/core/ntt.cpp` を include する。
