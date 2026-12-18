---
title: 疎行列の累乗と列ベクトルの積
documentation_of: //math/linear_algebra/sparse_matrix_power.cpp
---

## 説明
疎な正方行列 $A$ と列ベクトル $v$ から、$A^k v$ の全成分を mod $998244353$ で求める。

## できること
行列の次数を $N$、格納要素数を $M$ とする。

- `optional<vector<mint>> sparse_matrix_pow_apply(const SparseMatrix<mint>& a, long long k, const vector<mint>& v, uint64_t seed = random_device{}())`
  $A^k v$ を返す。乱択で最小多項式を推定し、最大 8 回の試行で検証に通らなければ `nullopt` を返す。$O(N(N+M) + N\log N\log k)$

## 使い方
`SparseMatrix<mint>` の第 $i$ 行に `(列番号, 値)` の組を入れる（同じ位置の値は加算する）。`v` には長さ $N$ の `vector<mint>` を渡す。
返り値が `nullopt` でなければ、`*result` で列ベクトル `vector<mint>` を取り出す。

```cpp
SparseMatrix<mint> a{ { {0, 1}, {1, 1} }, { {0, 1} } };
auto result = sparse_matrix_pow_apply(a, 5, {1, 0});
if (result) {
    const auto& y = *result;  // {8, 5}
}
```

## 実装上の補足
Wiedemann 法で得た候補 $f$ に対して、FastKitamasa で $r = x^k \bmod f$ を求める。$r(A)v$ と $f(A)v$ を同時に計算し、$f(A)v = 0$ なら $r(A)v$ を返す。
