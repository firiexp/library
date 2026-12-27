---
title: 繰り返し二乗法
documentation_of: //math/modular/pow.cpp
---

## 説明
繰り返し二乗法で $x^n \bmod M$ を求める。負の底も扱える。

## できること
- `T pow_(T x, T n, T M)`
  $n \ge 0$、$M \ge 1$ とする。$x^n$ を $M$ で割った余りを $0$ 以上 $M$ 未満で返す。64 ビット以下の整数型なら $O(\log n)$、128 ビット整数型なら $O(\log n \log M)$

## 使い方
`x`、`n`、`M` には同じ整数型を使う。$0^0=1$ とし、$M=1$ なら常に `0` を返す。

```cpp
long long r = pow_(-3LL, 5LL, 100LL);  // 57
```

## 実装上の補足
64 ビット以下の整数型では法に応じて Barrett 還元や Montgomery 乗算を使う。
x86-64 で除算のインラインアセンブリを無効にするには `FIRIEXP_DISABLE_ASM` を定義する。
