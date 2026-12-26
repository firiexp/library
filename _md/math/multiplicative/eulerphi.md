---
title: オイラーのφ関数(Euler Phi)
documentation_of: //math/multiplicative/eulerphi.cpp
---

## 説明
$1$ 以上 $x$ 以下で $x$ と互いに素な整数の個数 $\varphi(x)$ を求める。

## できること
- `T eulerphi(T x)`
  正の整数 $x$ に対して $\varphi(x)$ を返す。$x<2^{32}$ なら $O(\sqrt{x}/\log x)$、それ以外は $O(\sqrt{x})$
- `T eulerphi_from_factors(const vector<T>& factors)`
  $x$ の素因数を重複も含めて昇順に並べた長さ $F$ の列を受け取り、$\varphi(x)$ を返す。空列なら `1`。$\varphi(x)$ が `T` に収まる必要がある。$O(F)$

## 使い方
`T` には `bool` 以外の整数型を使う。
素因数分解済みなら `prime_factor` の結果を `eulerphi_from_factors` にそのまま渡せる。

```cpp
auto a = eulerphi(1000000000000LL);  // 400000000000
auto b = eulerphi_from_factors(vector<int>{2, 2, 3});  // 4
```

## 実装上の補足
`eulerphi` は素因数 $p$ ごとに $1-1/p$ を掛けていく。$2^{16}$ 未満の素数はあらかじめ表にまとめている。
