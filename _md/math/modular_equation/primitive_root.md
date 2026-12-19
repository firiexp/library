---
title: 原始根(Primitive Root)
documentation_of: //math/modular_equation/primitive_root.cpp
---

## 説明
素数 $p$ に対する最小の原始根を求める。

## できること
- `ll primitive_root(ll p)`
  $2 \le p < 2^{63}$ の素数 $p$ に対する最小の原始根を返す。調べる候補数を $G$、$p - 1$ の異なる素因数の個数を $K$ とすると、$p - 1$ の素因数分解（期待 $O(p^{1/4})$）に加えて $O(GK\log p)$

## 使い方
```cpp
ll g = primitive_root(998244353); // 3
```

## 実装上の補足
$p - 1$ を `primefactor_ll.cpp` で素因数分解した後、候補 $g = 2, 3, \ldots$ を Montgomery 乗算で順に判定する。
