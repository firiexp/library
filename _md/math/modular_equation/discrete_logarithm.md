---
title: 離散対数(Discrete Logarithm)
documentation_of: //math/modular_equation/discrete_logarithm.cpp
---

## 説明
整数 $x,y,m$ に対して、$x^k \equiv y \pmod m$ を満たす最小の非負整数 $k$ を求める。$x$ と $m$ が互いに素でない場合も扱える。

## できること
$r$ を $m$ の約数のうち $x$ と互いに素な最大のもの、$q_{\max}$ を $\bmod\, r$ での $x$ の乗法位数の最大素因数とする。

- `ll discrete_logarithm(ll x, ll y, ll mod)`
  最小の非負指数を返す。解がなければ `-1` を返す。$r$ と $\lambda(r)$ の素因数分解を除いて期待時間 $O(\sqrt{q_{\max}} + \log^2 m)$、作業領域 $O(\sqrt{q_{\max}})$。

## 使い方
`mod` に正の整数 $m$ を指定する。負の `x` と `y` は $m$ で正規化する。

```cpp
long long k = discrete_logarithm(2, 8, 11);  // 3
```

## 実装上の補足
$x$ と $m$ の最大公約数で割りながら小さい指数を調べ、互いに素な成分に帰着したあとは位数の素因数分解に基づく Pohlig–Hellman 法と BSGS で解を求める。
