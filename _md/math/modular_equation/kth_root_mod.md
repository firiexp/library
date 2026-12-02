---
title: 素数 mod 上での k 乗根
documentation_of: //math/modular_equation/kth_root_mod.cpp
---

## 説明
素数 $p$ を法として、整数 $y$ の $k$ 乗根を求める。

## できること
- `long long kth_root_mod(long long k, long long y, long long p)`
  $k \ge 0$ に対し、$x^k \equiv y \pmod p$ を満たす $0 \le x < p$ を1つ返す。解がなければ `-1`。$0^0 = 1$ とする。
  $m = (p-1)/\gcd(k,p-1)$、$h = \gcd(k,m)$ とすると、$h = 1$ なら $O(\log p)$。
  $h > 1$ では $h$ の素因数分解と $p$ の原始根探索を行う。
  $h$ の各素因数 $q$ について、$m$ の素因数分解における $q$ の指数を $e$ とすると、離散対数の計算に期待 $O(e(\log p + \sqrt q))$ 時間と $O(\sqrt q)$ の作業領域を使う。

## 使い方
```cpp
long long x = kth_root_mod(3, 8, 13); // 2, 5, 6 のいずれか
```
