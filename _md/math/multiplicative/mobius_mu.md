---
title: メビウス関数(単一値)
documentation_of: //math/multiplicative/mobius_mu.cpp
---

## 説明
正の整数 $n$ のメビウス関数 $\mu(n)$ を求める。

## できること
- `int mobius_mu(ll n)`
  $1 \le n < 2^{63}$ に対し $\mu(n)$ を返す。平方因子を持てば `0`、そうでなければ素因数の個数が奇数のとき `-1`、偶数のとき `1`。期待 $O(n^{1/4})$

## 使い方
```cpp
int a = mobius_mu(30);  // -1
int b = mobius_mu(12);  // 0
```

上限までの値をまとめて求めるときは `mobius_all` を使う。
