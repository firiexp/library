---
title: ベル数
documentation_of: //math/combinatorics/bell_numbers.cpp
---

## 説明
区別できる $i$ 個の要素を空でない部分集合に分割する方法の個数（ベル数）$B_i$ を求める。$B_0 = 1$。

## できること
値は NTT で設定した素数 $p$（既定は `998244353`）で割った余りで返す。$0 \le n < 2^{23}$、$n < p$ とする。

- `vector<mint> bell_numbers(int n)`
  $B_0, \ldots, B_n$ を返す。$O(n \log n)$

## 使い方
```cpp
auto b = bell_numbers(6);  // b[6] = 203
```

別の NTT 素数を使う場合は、`fps/core/ntt.cpp` の `ntt_mod`・`ntt_root`・`max_base` を変更し、`mint` の mod も合わせる。

## 実装上の補足
指数型母関数 $\exp(e^x - 1)$ の $n$ 次までの係数を形式的冪級数の `exp` で求める。
