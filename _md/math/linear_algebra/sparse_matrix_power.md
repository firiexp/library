---
title: 疎行列の累乗と列ベクトルの積
documentation_of: //math/linear_algebra/sparse_matrix_power.cpp
---

## 説明
疎な正方行列 $A$ と列ベクトル $v$ から、$A^k v$ の全成分を mod $998244353$ で求める。

## できること
行列の次数を $N$、格納した要素数を $M$ とする。

- `optional<vector<mint>> sparse_matrix_pow_apply(const SparseMatrix<mint>& a, long long k, const vector<mint>& v, uint64_t seed = random_device{}())`
  $A^k v$ を返す。$N \le 2^{22}$、$k \ge 0$ とする。追加領域は $O(N)$。
  - $k = 0$ または $v = 0$ なら $v$ を返す。$O(N)$
  - $1 \le k \le 2N$ なら行列と列ベクトルの積を $k$ 回求める。$O(k(N+M))$
  - $k > 2N$ なら乱択を使う。最大 8 回の試行で検証に通らなければ `nullopt` を返す。$O(N(N+M)+N\log N\log k)$

## 使い方
`SparseMatrix<mint>` の第 $i$ 行に `(列番号, 値)` の組を入れる。同じ位置の値は加算する。`v` には長さ $N$ の `vector<mint>` を渡す。
返り値が `nullopt` でなければ、`*result` で列ベクトル `vector<mint>` を取り出す。

```cpp
SparseMatrix<mint> a{ { {0, 1}, {1, 1} }, { {0, 1} } };
auto result = sparse_matrix_pow_apply(a, 5, {1, 0});
if (result) {
    const auto& y = *result;
}
```

この例で求めるベクトルは $(8,5)^{\mathsf{T}}$。

## 実装上の補足
Wiedemann 法で $f(A)v=0$ を満たす多項式 $f$ の候補を求める。
乱数で選んだ列ベクトル $u$ に対して、数列 $u^{\mathsf{T}} A^i v$ の先頭から最大 $2N$ 項を使う。
FastKitamasa で $r=x^k\bmod f$ を求め、$f(A)v=0$ を確認できたときだけ $r(A)v$ を返す。
