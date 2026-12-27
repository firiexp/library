---
title: ベル数
documentation_of: //math/combinatorics/bell_numbers.cpp
---

## 説明
区別できる $i$ 個の要素を空でない部分集合に分割する方法の個数（ベル数）$B_i$ を求める。$B_0=1$。

## できること
- `vector<mint> bell_numbers(int n)`
  $B_0,\ldots,B_n$ を NTT の法 $p$（既定は `998244353`）で割った余りの列を返す。$0\le n<\min(2^{23},p)$ とする。既定の法では時間 $O(n\log n)$、作業領域 $O(n)$

## 使い方
```cpp
auto b = bell_numbers(6);  // b[6] = 203
```

別の NTT 素数を使う場合は、`fps/internal/ntt_base.cpp` の `ntt_mod` と `ntt_root` を変更し、`mint` の法も合わせる。必要な長さの NTT が使えない場合の時間は $O(n^2)$。

## 実装上の補足
指数型母関数 $Y=\exp(e^x-1)$ は $xY'=xe^xY$ を満たす。内部実装 `series_recurrence.cpp` でこの微分方程式を解き、$x^i$ の係数に $i!$ を掛けて $B_i$ を得る。
