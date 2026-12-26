---
title: Many Factorials
documentation_of: //math/combinatorics/many_factorials.cpp
---

## 説明
非負整数の列に対し、各要素の階乗を $P=998244353$ で割った余りを求める。

## できること
クエリ数を $Q$ とする。階乗を一定間隔で表に保存し、近くの値を使って各クエリに答える。
保存する間隔をブロック幅 $B$、その幅の表の要素数を $K$ とする。

- `vector<mint> many_factorials(const vector<long long>& ns)`
  各 `ns[i]` の階乗を $P$ で割った余りを入力順に返す。`ns[i]` が $P$ 以上なら `0`。
  - 幅 $B=1$ では通常の階乗表を使う。構築済みなら $O(Q+\log P)$、表を作る場合は $O(K+Q+\log P)$
  - 幅 $B>1$ では $O(QB+\log P)$。表を作るときや広げるときは $O((B+K)\log B)$ が加わる
  - 表の構築を含む作業領域は $O(B+K+Q)$。呼び出し間で幅ごとに表を再利用する

## 使い方
```cpp
vector<long long> ns = {3, 7, 5, 998244353};
auto ans = many_factorials(ns);  // {6, 5040, 120, 0}
```

## 実装上の補足
$P/2<n<P$ では Wilson の定理を使い、$(P-1-n)!$ の逆元から $n!$ を求める。
ブロック幅の候補は $1$ と、$64$ 以上 $16384$ 以下の2の累乗である。表の拡張量と境界までの距離をもとに選ぶ。
ブロックごとの積は `sample_point_shift` でまとめて求める。
