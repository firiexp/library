---
title: ベルヌーイ数
documentation_of: //math/combinatorics/bernoulli_numbers.cpp
---

## 説明
指数型母関数 $\frac{x}{e^x - 1}$ で定まるベルヌーイ数 $B_i$（$B_1 = -1/2$）を求める。

## できること
値は NTT で設定した素数 $p$（既定は `998244353`）で割った余りで返す。$0 \le n < 2^{23}$、$n + 1 < p$ とする。

- `vector<mint> bernoulli_numbers(int n)`
  $B_0, \ldots, B_n$ を返す。$O(n \log n)$

## 使い方
```cpp
auto b = bernoulli_numbers(6);
```

`b[6]` は `mint(42).inv()` と等しい。

別の NTT 素数を使う場合は、`fps/core/ntt.cpp` の `ntt_mod` と `ntt_root` を変更し、`mint` の mod も合わせる。

## 実装上の補足
$B(x) = x/(e^x - 1)$ とおくと、

$$
B(x) - xB'(x) = \frac{x^2}{e^x + e^{-x} - 2}
$$

が成り立つ。$x^2$ を変数として右辺を展開し、偶数番目のベルヌーイ数を求める。奇数番目は $B_1$ を除いてすべて $0$。
