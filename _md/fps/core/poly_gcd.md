---
title: 多項式の拡張GCDと逆元
documentation_of: //fps/core/poly_gcd.cpp
---

## 説明
$\mathbb{F}_{998244353}$ 上の多項式の拡張 GCD と、多項式を法とする逆元を求める。

## できること
係数列 `f.v` と `g.v` のうち長い方の長さを $N$ とする。

- `PolyExtGcd poly_extgcd(poly f, poly g)`
  最大公約数 $d$ と $fx+gy=d$ を満たす組 `{d, x, y}` を返す。$d\ne 0$ なら $d$ の最高次係数を $1$ にそろえる。$O(N\log^2 N)$
- `optional<poly> poly_inv_mod(poly f, poly g)`
  $g\ne 0$ とする。$fh\equiv 1\pmod g$ かつ $\deg h<\deg g$ を満たす $h$ を返す。$f$ と $g$ が互いに素でなければ `nullopt`。$g$ が定数なら零多項式を返す。$O(N\log^2 N)$

## 使い方
```cpp
poly f(vector<mint>{1, 1}), g(vector<mint>{1, 1, 1});
auto [d, x, y] = poly_extgcd(f, g); // d = 1, x = -X, y = 1
auto h = poly_inv_mod(f, g);         // h = -X (mod g)
```

## 実装上の補足
Half-GCD 法を使い、ベズー係数を復元するときに変換行列の NTT の結果を再利用する。
計算途中の NTT の変換長が $2^{23}$ 以下に収まる必要がある。
