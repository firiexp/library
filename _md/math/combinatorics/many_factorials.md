---
title: Many Factorials
documentation_of: //math/combinatorics/many_factorials.cpp
---

## 説明
非負整数の列に対し、各要素の階乗を $P=998244353$ で割った余りを求める。

## できること
クエリ数を $Q$ とする。

- `vector<mint> many_factorials(const vector<long long>& ns)`
  各 `ns[i]` の階乗を $P$ で割った余りを入力順に返す。`ns[i]` が $P$ 以上なら `0`。内部で選ぶブロック幅を $B$、その幅の表の要素数を $K$ とすると、$B=1$ で構築済みなら $O(Q+\log P)$（構築込み $O(K+Q+\log P)$）、$B>1$ なら $O(QB+\log P)$（構築・拡張込み $O((B+K)\log B + QB + \log P)$）、作業領域 $O(B+K+Q)$

## 使い方
```cpp
vector<long long> ns = {3, 7, 5, 998244353};
auto ans = many_factorials(ns);  // {6, 5040, 120, 0}
```

## 実装上の補足
$P/2<n<P$ では Wilson の定理で $(P-1-n)!$ の逆元から $n!$ を求め、ブロックごとの積は `sample_point_shift` で計算する。
ブロック幅は $1$ と $64$ 以上 $16384$ 以下の 2 の累乗から選び、作成した表は呼び出し間で幅ごとに再利用する。
