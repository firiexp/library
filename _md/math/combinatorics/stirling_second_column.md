---
title: 第二種Stirling数(k固定)
documentation_of: //math/combinatorics/stirling_second_column.cpp
---

## 説明
固定した $k$ に対し、区別できる $i$ 個の要素を空でない $k$ 個の部分集合に分割する第二種 Stirling 数 $S(i, k)$ を求める。

## できること
値は NTT で設定した素数 $p$（既定は `998244353`）で割った余りで返す。$0 \le n < 2^{22}$、$k \ge 0$、$n < p$ とする。

- `vector<mint> stirling_second_column(int n, int k)`
  $S(0, k), \ldots, S(n, k)$ を返す。$i < k$ の要素は `0`。$O(n \log n)$

## 使い方
```cpp
auto s = stirling_second_column(5, 2);  // s[5] = 15
```

別の NTT 素数を使う場合は、`fps/core/ntt.cpp` の `ntt_mod`・`ntt_root`・`max_base` を変更し、`mint` の mod も合わせる。

## 実装上の補足
指数型母関数 $\frac{(e^x - 1)^k}{k!}$ の係数を、$\frac{e^x - 1}{x}$ に対する形式的冪級数の `log` と `exp` で求める。
