---
title: 素数数え上げ(Prime Counting)
documentation_of: //math/prime/counting_primes.cpp
---

## 説明
Lehmer のアルゴリズムで、整数 $n$ 以下の素数の個数を求める。

## できること
篩の上限を $B = 5 \times 10^6$ とする。

- `long long counting_primes(long long n)`
  $n$ 以下の素数の個数を返す。入力の上限は $(B+1)^2-1$（約 $2.5 \times 10^{13}$）。初回の前計算は $O(B \log\log B)$

## 使い方
$n \le 10^{11}$ 程度での利用を想定する。

```cpp
long long count = counting_primes(1000000000);  // 50847534
```

## 実装上の補足
初回呼び出し時に前計算を行い、約 62 MB の表を以降の呼び出しでも保持する。
