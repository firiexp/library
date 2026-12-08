---
title: 二項係数(mod p^q)
documentation_of: //math/combinatorics/binom_mod_prime_power.cpp
---

## 説明
素数冪 $p^q$ を法とする二項係数 `C(n, k)` を扱う。

## できること
- `BinomModPrimePower(ll p, int q)`
  素数 $p$ と $q \ge 1$ に対し、法 $p^q$ 用のテーブルを作る。時間・領域 $O(p^q)$
- `ll C(ll n, ll k)`
  `C(n, k) mod p^q` を返す。`k < 0` または `k > n` なら `0`。$q=1$ なら $O(\log \min(k, n-k))$、$q>1$ なら $O(\log n + q\log(p))$
- `pair<ll, ll> factorial(ll n) const`
  $n \ge 0$ に対し、$n! = p^e u$（$p \nmid u$）と書いたときの $(u \bmod p^q, e)$ を返す。$O(\log n)$
- `ll modulus()`
  法 `p^q` を返す。$O(1)$

## 使い方
`BinomModPrimePower binom(p, q);` を作り、`binom.C(n, k)` を呼ぶ。
一般の法をまとめて扱う場合は `math/combinatorics/binom_mod.cpp` の `BinomMod(m)` を使う。

## 実装上の補足
`q=1` では Lucas の定理、`q>1` では $p$ を除いた階乗の比と $p$ の指数を分けて計算する。
