---
title: 素数 mod 上での k 乗和
documentation_of: //math/modular/power_sum.cpp
---

## 説明
素数 mod 上で $\sum_{i=1}^n i^k$ を求める。

## できること
$P$ を `MOD`、$x$ を $n \bmod P$、$m$ を $\min(x,k+1)$ とする。$\pi(m)$ は $m$ 以下の素数の個数を表す。

- `mint power_sum(long long n, int k)`
  $n \ge 0$、$k \ge 0$ とし、$P$ は $k + 1 < P < 2^{31}$ を満たす素数とする。$\sum_{i=1}^n i^k \bmod P$ を返す。$k=0$ または $x=0$ なら $O(1)$、$0 < x \le k+1$ かつ $k>0$ なら $O(m+\pi(m)\log k)$、$x>k+1$ かつ $k>0$ なら $O(k+\log P)$

## 使い方
`math/modular/power_sum.cpp` を読み込み、上限 `n` と指数 `k` を渡す。

```cpp
constexpr int MOD = 101;
#include "math/modular/power_sum.cpp"

mint sum = power_sum(105, 2);
```

この例の返り値は `30`。

## 実装上の補足
累積和を次数 $k + 1$ 以下の多項式とみなす。$x>k+1$ のときは $0$ から $k+1$ までの標本点を使い、Lagrange 補間で $x$ における値を求める。
