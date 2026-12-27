---
title: Miller-Rabin素数判定
documentation_of: //math/prime/miller_rabin.cpp
---

## 説明
整数が素数かどうかを Miller-Rabin 法で決定的に判定する。

## できること
- `bool miller_rabin(T n)`
  整数 $n < 2^{63}$ が素数なら `true`、それ以外は `false` を返す。$n \le 1$ なら負数も含めて $O(1)$、$n \ge 2$ なら $O(\log n)$

## 使い方
```cpp
bool p1 = miller_rabin(998244353LL);  // true
bool p2 = miller_rabin(998244355LL);  // false
```

## 実装上の補足
小さな素数で割り切れるかを調べ、残った数には Montgomery 乗算を使う。
底 $2$ で合成数と判定できなければ、残りの底のべき乗をまとめて計算する。
$n < 2^{32}$ なら 32 bit、それ以上なら 64 bit の整数で剰余を保持する。
