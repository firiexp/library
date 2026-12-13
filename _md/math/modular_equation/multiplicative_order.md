---
title: 乗法位数(Multiplicative Order)
documentation_of: //math/modular_equation/multiplicative_order.cpp
---

## 説明
整数 $x$ に対し、$x^e \equiv 1 \pmod m$ を満たす最小の正整数 $e$（乗法位数）を求める。

## できること
- `long long multiplicative_order(long long x, long long m)`
  $m \ge 1$ とする。$x^e \equiv 1 \pmod m$ を満たす最小の正整数 $e$ を返す。$m = 1$ なら `1`、$x$ と $m$ が互いに素でなければ `-1` を返す。
  $m$ と $\varphi(m)$ の素因数分解を除いて $O(\log^2 m)$

## 使い方
```cpp
auto period = multiplicative_order(10, 27); // 3
```
