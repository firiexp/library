---
title: 二項係数(mod p^q)
documentation_of: //math/combinatorics/binom_mod_prime_power.cpp
---

## 説明
素数冪を mod とする二項係数 $\binom{n}{k}\bmod p^q$ を求める。

## できること
- `BinomModPrimePower(ll p, int q)`
  素数 $p$ と $q \ge 1$ に対し、mod $p^q$ のテーブルを作る。$p^q$ は `int` に収まる範囲で指定する。時間・領域 $O(p^q)$
- `ll C(ll n, ll k) const`
  $\binom{n}{k}\bmod p^q$ を返す。`k < 0` または `k > n` なら `0`。$q=1$ なら $O(\log \min(k, n-k))$、$q>1$ なら $O(\log n)$
- `pair<ll, ll> factorial(ll n) const`
  $n \ge 0$ に対し、$n! = p^e u$（$p \nmid u$）と書いたときの $(u \bmod p^q, e)$ を返す。$O(\log n)$
- `ll modulus() const`
  $p^q$ を返す。$O(1)$

## 使い方
`BinomModPrimePower binom(p, q);` を作り、`binom.C(n, k)` を呼ぶ。
一般の mod には `math/combinatorics/binom_mod.cpp` の `BinomMod(m)` を使う。

```cpp
BinomModPrimePower binom(3, 2);  // mod 9
long long c = binom.C(5, 2);     // 1
```

## 実装上の補足
$q=1$ では Lucas の定理を使う。$q>1$ では階乗から $p$ の因子を取り除いた部分と $p$ の指数を別々に求める。
$1\le i<p^q$ のうち $p$ の倍数を除いた $i$ と $p^q-i$ を組にすると、同じテーブルから分母の逆元も求められる。
