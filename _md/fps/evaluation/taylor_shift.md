---
title: Taylor Shift
documentation_of: //fps/evaluation/taylor_shift.cpp
---

## 説明
多項式 `f(x)` から `f(x + c)` の係数列を計算する。
`998244353` 上の `poly` を使う。

## できること
`f` の係数列の長さを $N$ とする。

- `poly taylor_shift(const poly& f, mint c)`
  `f(x + c)` の係数列を長さ $N$ で返す。$N \le 2^{22}$。$O(N\log N)$

## 使い方
`poly f` とシフト量 `c` を渡して `taylor_shift(f, c)` を呼ぶ。

## 実装上の補足
階乗と逆階乗で重み付けして 1 回の畳み込みに帰着する。
