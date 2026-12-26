---
title: 一次式の剰余の最小値
documentation_of: //math/integer/min_of_mod_of_linear.cpp
---

## 説明
$0 \le x < n$ における $(ax + b) \bmod m$ の最小値と、それを取る最小の $x$ を求める。

## できること
$n \ge 1$、$m \ge 1$、$0 \le a, b < m$ とする。

- `ll min_of_mod_of_linear(ll n, ll m, ll a, ll b)`
  $(ax + b) \bmod m$ の最小値を返す。$O(\log m)$
- `pair<ll, ll> min_of_mod_of_linear_with_index(ll n, ll m, ll a, ll b)`
  最小値 $v$ と、それを取る最小の $x$ を `{v, x}` で返す。$O(\log m)$

## 使い方
```cpp
auto [v, x] = min_of_mod_of_linear_with_index(10, 12, 8, 10); // v = 2, x = 2
```

## 実装上の補足
Euclid の互除法で剰余の増減幅と対応する添字の差を求め、最小値と添字を同時に更新する。
最小値だけを求める場合、$n \ge m$ なら $b \bmod \gcd(a,m)$ を返す。
