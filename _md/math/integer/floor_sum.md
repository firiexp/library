---
title: Floor Sum
documentation_of: //math/integer/floor_sum.cpp
---

## 説明
$\sum_{i=0}^{n-1} \lfloor (ai+b)/m \rfloor$ を求める。

## できること
- `T floor_sum<T = ll>(ll n, ll m, ll a, ll b)`
  $n \ge 0$、$m \ge 1$ に対して床関数の和を返す。`a` と `b` は `ll` の全範囲を指定できる。$O(\log m)$

## 使い方
総和が収まる整数型を `T` に指定する。省略すると `ll` を使う。
総和が `ll` に収まらないときも、剰余だけが必要なら `mint` を指定できる。

```cpp
ll sum = floor_sum(2, 3, -1, 0);                    // -1
mint rem = floor_sum<mint>(4000000000LL, 1, 2, 0);  // 469423897 (MOD = 998244353)
```

## 実装上の補足
係数を $[0,m)$ に正規化してから Euclid の互除法で問題を縮小する。
$n,m$ がともに $2^{32}$ 未満なら、縮小中の積と和を符号なし64ビット整数で計算する。
