---
title: 整数の分割数
documentation_of: //math/combinatorics/partition_numbers.cpp
---

## 説明
整数 $n$ の分割数 $p(n)$ を求める。
$p(n)$ は次を満たす正整数列 $(a_1,\ldots,a_k)$ の個数である。

$$
1\leq a_1\leq\cdots\leq a_k,\qquad \sum_{i=1}^{k}a_i=n
$$

$k$ は任意の非負整数とし、空列も 1 通りと数えるので $p(0)=1$。

## できること
- `vector<mint> partition_numbers(int n)`
  $p(0),\ldots,p(n)$ を NTT の法（既定は `998244353`）で割った余りの列を返す。$0\le n<2^{23}$ とする。既定の法では時間 $O(n\log n)$、領域 $O(n)$

## 使い方
```cpp
auto p = partition_numbers(5);
```

返り値は `{1, 1, 2, 3, 5, 7}`。

別の NTT 素数を使う場合は、`fps/internal/ntt_base.cpp` の `ntt_mod` と `ntt_root` を変更し、`mint` の法も合わせる。必要な長さの NTT が使えない場合の時間は $O(n\sqrt n)$。

## 実装上の補足
Euler の五角数定理から、分割数の母関数を次のように表せる。

$$
\sum_{n\geq0}p(n)x^n
=\frac{1}{\prod_{j\geq1}(1-x^j)}
=\frac{1}{1+\sum_{k\geq1}(-1)^k\left(x^{k(3k-1)/2}+x^{k(3k+1)/2}\right)}
$$

分母の非零項は $O(\sqrt n)$ 個ある。次数だけを記録し、内部実装 `series_inverse.cpp` で逆数を求めるときに必要な範囲の係数を書き込む。
残りの項数が少ない場合は、分母の非零項を使った漸化式で続きを求める。
