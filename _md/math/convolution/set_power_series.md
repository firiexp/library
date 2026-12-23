---
title: 集合冪級数の指数と対数
documentation_of: //math/convolution/set_power_series.cpp
---

## 説明
集合冪級数では $n$ 要素の集合の各部分集合 $S$ に係数 $f(S)$ を割り当てる。

$f(\varnothing)=0$ とする。$\Pi(S)$ を $S$ の分割全体とする。各分割 $\pi$ は空でないブロックからなり、ブロックの順序は区別しない。指数 $g=\exp f$ の係数は各ブロック $B$ の重み $f(B)$ を掛け合わせ、分割全体で足して求める。
$$
g(S)=\sum_{\pi\in\Pi(S)}\prod_{B\in\pi} f(B).
$$
空集合には空の分割が1つあり、$g(\varnothing)=1$ となる。

対数はこの対応の逆で、$g(\varnothing)=1$ を満たす $g$ から $f=\log g$ を復元する。$f(\varnothing)=0$ とし、空でない $S$ では $g(S)$ から2ブロック以上の分割の寄与を引く。
$$
f(S)=g(S)-\sum_{\substack{\pi\in\Pi(S)\\|\pi|\ge 2}}\prod_{B\in\pi} f(B).
$$
右辺の各ブロック $B$ は $S$ より小さいため、この式で係数が順に定まる。

## できること
部分集合 $S$ をビットマスクで表し、長さ $2^n$ の配列の添字 $S$ に係数を格納する。
`int` が32ビットのとき、AVX2 でゼータ変換の結果を引き継ぐ場合は $n\le 30$、それ以外は $n\le 27$ とする。

- `vector<T> set_power_series_exp(const vector<T> &f)`
  `f[0] == 0` を満たす集合冪級数の指数を返す。時間 $O(n^2 2^n)$、領域 $O(n 2^n)$
- `vector<T> set_power_series_log(const vector<T> &f)`
  `f[0] == 1` を満たす集合冪級数の対数を返す。時間 $O(n^2 2^n)$、領域 $O(n 2^n)$

## 使い方
係数型 `T` には単位元を持つ可換環を使う。`T{}` と `T(0)` は加法の単位元、`T(1)` は乗法の単位元とする。`+=`、`-=`、乗算、等値比較が必要。除算は不要で、合成数を mod とする `modint` も使える。

次の例で2要素をまとめたブロックの重みは $5$、1要素ずつに分けたときの重みの積は $2\cdot 3$ となる。

```cpp
vector<long long> block = {0, 2, 3, 5};
auto total = set_power_series_exp(block);  // {1, 2, 3, 11}
auto recovered = set_power_series_log(total);  // {0, 2, 3, 5}
```

## 実装上の補足
`modint<M>` で $1 \le M \le 2^{31}$、$n \ge 7$ のときは、AVX2 を使える環境で部分集合の大きさごとにゼータ変換の結果を引き継ぐ。
それ以外では部分集合畳み込みを繰り返す。
