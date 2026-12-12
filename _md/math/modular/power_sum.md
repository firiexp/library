---
title: 素数 mod 上での k 乗和
documentation_of: //math/modular/power_sum.cpp
---

## 説明
素数 mod 上で $\sum_{i=1}^n i^k$ を求める。

## できること
- `mint power_sum(long long n, int k)`
  $n \ge 0$、$k \ge 0$ とし、`MOD` は $k + 1 < \mathrm{MOD}$ を満たす素数とする。$\sum_{i=1}^n i^k \bmod \mathrm{MOD}$ を返す。$O(k)$

## 使い方

```cpp
#include "math/modular/power_sum.cpp"

mint sum = power_sum(105, 2); // 30
```

## 実装上の補足
累積和を次数 $k + 1$ 以下の多項式とみなし、$k + 1$ 以下の標本点から Lagrange 補間で $n \bmod \mathrm{MOD}$ における値を評価する。
