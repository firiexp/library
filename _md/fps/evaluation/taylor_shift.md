---
title: Taylor Shift
documentation_of: //fps/evaluation/taylor_shift.cpp
---

## 説明
多項式 $f(x)$ と定数 $c$ から、$f(x+c)$ の係数を $998244353$ で割った余りを求める。

## できること
係数列の長さを $N$ とする。

- `poly taylor_shift(poly f, mint c)`
  $f(x+c)$ の係数を定数項から順に長さ $N$ で返す。$N \le 2^{22}$。$O(N\log N)$

## 使い方
```cpp
poly f(vector<mint>{1, 2, 3});
poly g = taylor_shift(f, 2);  // {17, 14, 3}
```

元の係数列が不要なら、`taylor_shift(std::move(f), c)` でコピーを省ける。

## 実装上の補足
次数が小さいときは Horner 法を使う。次数が大きいときは最高次の係数をそのまま残し、残りの係数を階乗と逆階乗で重み付けした列の循環畳み込みで求める。
