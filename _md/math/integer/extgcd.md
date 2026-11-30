---
title: 拡張ユークリッド互除法(Extended GCD)
documentation_of: //math/integer/extgcd.cpp
---

## 説明
整数 $a, b$ に対し、最大公約数 $g$ と $ax + by = g$ を満たす整数 $x, y$ を求める。

## できること
- `T extgcd(T a, T b, T& x, T& y)`
  非負の最大公約数 $g$ を返し、$ax+by=g$ を満たす係数を `x`, `y` に格納する。$a=b=0$ のときは $g=0$。`T` には $g$ を表せる符号付き整数型を使う。$O(\log\min(|a|,|b|))$

## 使い方
```cpp
long long x, y;
long long g = extgcd(-6LL, 4LL, x, y);  // g = 2, x = -1, y = -1
```
