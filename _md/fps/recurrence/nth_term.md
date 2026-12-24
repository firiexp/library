---
title: 有理型母関数のN項目
documentation_of: //fps/recurrence/nth_term.cpp
---
## 説明
有理型母関数 $P(x)/Q(x)$ の $x^n$ の係数を mod $998244353$ で求める。

## できること
`p`、`q` の長さをそれぞれ $n+1$ で抑えたときの最大値を $D$ とする。

- `mint nth_term(const poly &p, const poly &q, ll n)`
  $P(x)/Q(x)$ の $x^n$ の係数を返す。$n \ge 0$、`q[0] != 0`、$D \le 2^{22}$ とする。
  時間 $O(D\log D\log(2+n/D))$、追加領域 $O(D)$

## 使い方
係数列が空の `p` は零多項式 $P(x)=0$ として扱う。
線形漸化式 $a_n = c_0 a_{n-1} + \cdots + c_{k-1} a_{n-k}$ なら、$Q(x) = 1 - c_0 x - \cdots - c_{k-1} x^k$ を作って使う。

```cpp
poly q(k + 1);
q[0] = 1;
for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
poly p = (poly(a) * q).cut(k);
mint ans = nth_term(p, q, n);
```

## 実装上の補足
NTT を使った Bostan-Mori 法で添字を半分ずつに減らし、添字が小さくなったら分母の逆数を必要な次数まで展開する。
分母の非零項が2つなら、分母の逆数を等比級数として展開し、必要な係数を直接求める。
