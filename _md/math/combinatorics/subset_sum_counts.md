---
title: 和ごとの部分集合数
documentation_of: //math/combinatorics/subset_sum_counts.cpp
---

## 説明
非負の重み列から、和が $0,1,\ldots,T$ になる部分集合の個数を求める。
同じ重みでも添字が異なれば別の要素として数える。

## できること
要素数を $N$、`max_sum` を $T$ とする。
$1$ 以上 $T$ 以下の重みの総和を $S$、最大公約数を $g$ とし、$L=\lfloor\min(S,T)/g\rfloor$ とおく。該当する重みがなければ $L=0$ とする。

- `vector<mint> subset_sum_counts(const vector<int>& weights, int max_sum)`
  和が $0,1,\ldots,T$ になる部分集合の個数を mod $998244353$ で順に返す。
  重みは非負、$0\leq T<998244353$ とし、内部の NTT の変換長は $2^{23}$ 以下とする。
  時間 $O(N+T+L\log L)$、返り値を除く領域 $O(L)$

## 使い方
`math/combinatorics/subset_sum_counts.cpp` を読み込み、重み列と和の上限を渡す。

```cpp
auto counts = subset_sum_counts({0, 1, 1, 3}, 4);
```

返り値は `{2, 4, 2, 2, 4}`。
重み0が $z$ 個ある場合は、全ての個数を $2^z$ 倍する。
上限を超える重みは無視する。

## 実装上の補足
重みを最大公約数で割り、補集合との対称性を使って必要な次数まで計算する。
要素数が少なければ動的計画法を使い、重みが小さければ母関数の対数微分から得た漸化式を使う。
一般には重み $v$ の頻度を $c_v$ として $\prod_{v>0}(1+x^v)^{c_v}$ の対数を求め、形式的冪級数の指数関数で係数を得る。
