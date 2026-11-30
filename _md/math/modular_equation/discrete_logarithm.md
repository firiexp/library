---
title: 離散対数(Discrete Logarithm)
documentation_of: //math/modular_equation/discrete_logarithm.cpp
---

## 説明
整数 $x,y,m$ に対して、$x^k \equiv y \pmod m$ を満たす $k$ を求める。$x$ と $m$ が互いに素でない場合も扱える。

## できること
- `ll discrete_logarithm(ll x, ll y, ll mod)`
  最小の非負指数を返す。解がなければ `-1` を返す。期待時間 $O(\sqrt m)$、領域 $O(\sqrt m)$。

## 使い方
`mod` に正の整数 $m$ を指定する。負の `x` と `y` は $m$ で正規化する。

## 実装上の補足
extended BSGS を使う。最初のブロックの冪を順に調べ、解が見つかるか剰余が一巡すれば、ハッシュ表を作らずに探索を終える。
