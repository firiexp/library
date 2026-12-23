---
title: 連続標本点からの1点評価
documentation_of: //fps/evaluation/sample_point_eval.cpp
---

## 説明
次数 $N$ 未満の多項式の値 $f(0),\ldots,f(N-1)$ から、任意の1点での値 $f(x)$ を Lagrange 補間で求める。

## できること
$N$ を `ys.size()`、$P$ を $2^{31}$ 未満の固定の素数 mod とする。

- `Mint sample_point_eval(const vector<Mint>& ys, Mint x)`
  $N \leq P$ とする。`ys[i] = f(i)` として $f(x)$ を返す。`ys` が空なら $0$ を返す。作業領域は $O(1)$。時間は既知点なら $O(1)$、それ以外は $O(N+\log P)$

## 使い方
`fps/evaluation/sample_point_eval.cpp` を読み込み、値列と評価点を同じ `modint<P>` 型で渡す。
$P$ には $998244353$ と $1000000007$ のどちらも使える。
補間には `Mint::raw`、`Mint::get_mod`、メンバー `val` と減算、乗算、除算を使う。
`fps/core/ntt.cpp` を先に読み込むと、`MOD` の定義を省いて mod $998244353$ の `mint` を使える。

```cpp
vector<mint> ys = {1, 4, 9};
mint value = sample_point_eval(ys, mint(5));
```

この例の返り値は `36`。

## 実装上の補足
隣り合う補間係数の比を使い、分母をまとめて最後に割る。`Factorial<Mint>` の共有キャッシュは使わない。
`Factorial` も使う場合は `math/combinatorics/factorial.cpp` を別に読み込む。
