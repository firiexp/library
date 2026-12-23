---
title: 二項係数(合成数mod)
documentation_of: //math/combinatorics/binom_mod.cpp
---

## 説明
二項係数 $\binom{n}{k}\bmod m$ を求める。$m$ を素因数分解し、素数冪ごとのテーブルと CRT の併合係数を前計算する。
$1\le m\le10^6$、$0\le n\le10^{18}$ を扱う。

## できること
$m$ の異なる素因数の個数を $s$ とし、$m=\prod_{i=1}^s p_i^{q_i}$ とする。

- `BinomMod(m)`：mod $m$ のテーブルを構築する。時間 $O(\sqrt m+\sum_i p_i^{q_i})$、領域 $O(\sum_i p_i^{q_i})$
- `ll C(ll n, ll k) const`：$\binom{n}{k}\bmod m$ を返す。$m=1$、$k<0$、$k>n$ なら $0$。$O(s\log n)$
- `ll modulus() const`：$m$ を返す。$O(1)$

## 使い方
```cpp
BinomMod binom(12);
auto value = binom.C(10, 3);
```

この例の結果は $0$。素数冪だけを扱う場合は `BinomModPrimePower` も使える。
