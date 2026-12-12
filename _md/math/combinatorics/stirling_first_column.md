---
title: 符号付き第一種Stirling数(k固定)
documentation_of: //math/combinatorics/stirling_first_column.cpp
---

## 説明
固定した $k$ に対し、下降階乗 $\prod_{j=0}^{i-1}(x - j)$ の $x^k$ の係数である符号付き第一種 Stirling 数 $s(i, k)$ を求める。

## できること
値は NTT で設定した素数 $p$（既定は `998244353`）で割った余りで返す。$0 \le n < 2^{22}$、$k \ge 0$、$n < p$ とする。

- `vector<mint> stirling_first_column(int n, int k)`
  $s(0, k), \ldots, s(n, k)$ を返す。$i < k$ の要素は `0`。$O(n \log n)$

## 使い方
```cpp
auto s = stirling_first_column(5, 2);  // s[5] = mint(-50)
```

別の NTT 素数を使う場合は、`fps/core/ntt.cpp` の `ntt_mod`・`ntt_root`・`max_base` を変更し、`mint` の mod も合わせる。

## 実装上の補足
指数型母関数 $\frac{(\log(1 + x))^k}{k!}$ の係数を、$\frac{\log(1+x)}{x}$ に対する形式的冪級数の `log` と `exp` で求める。
