---
title: 整数平方根(Integer Square Root)
documentation_of: //math/integer/isqrt.cpp
---

## 説明
`floor(sqrt(x))` を返す。
`sqrtl` の結果を起点に前後へ補正して誤差を潰す。

## できること
- `ull Isqrt(const ull& x)`
  $\lfloor \sqrt{x} \rfloor$ を返す。$O(1)$

## 使い方
`unsigned long long` 範囲で使う。

```cpp
unsigned long long r = Isqrt(100);  // 10
unsigned long long s = Isqrt(99);   // 9
```
