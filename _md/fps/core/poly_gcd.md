---
title: 多項式の拡張GCDと逆元
documentation_of: //fps/core/poly_gcd.cpp
---

## 説明
$\mathbb{F}_{998244353}$ 上で 多項式の拡張gcd、多項式を法としたときの逆元を求める。

## できること
2つの係数列のうち長い方の長さを $N$ とする。

- `PolyExtGcd poly_extgcd(poly f, poly g)`
  最大公約数 $d$ と $fx+gy=d$ を満たす ${d, x, y}$ を返す。$d\ne 0$ なら最高次係数を1にそろえる。$O(N\log^2 N)$
- `optional<poly> poly_inv_mod(poly f, poly g)`
  $g\ne 0$ を前提とする。$fh\equiv 1\pmod g$ かつ $\deg h<\deg g$ を満たす $h$ を返す。$f$ と $g$ が互いに素でなければ `nullopt`。 $O(N\log^2 N)$

## 使い方

```cpp
poly f(vector<mint>{1, 1}), g(vector<mint>{1, 1, 1});
auto [d, x, y] = poly_extgcd(f, g); // d = 1, x = -X, y = 1
auto h = poly_inv_mod(f, g);         // h = -X (mod g)
```
