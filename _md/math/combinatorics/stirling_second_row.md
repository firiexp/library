---
title: 第二種Stirling数の列
documentation_of: //math/combinatorics/stirling_second_row.cpp
---

## 説明
$N$ 個の区別できる要素を $k$ 個の空でないグループへ分割する第二種 Stirling 数 $S(N,k)$ を、$k=0,\ldots,K$ について求める。
グループの順序を区別する場合は $k!$ 倍する。

## できること
$0\le N\le\mathrm{LLONG\_MAX}$、$0\le K\le 4{,}194{,}303$ とする。法は $p=998244353$ とする。

- `vector<mint> stirling_second_row(long long n, int k)`
  $S(N,0),\ldots,S(N,K)$ を $p$ で割った余りの列を返す。$S(0,0)=1$ で、$j>N$ なら $S(N,j)=0$。時間 $O(K\log K)$、領域 $O(K)$

## 使い方
$N$ が法以上でも、`n` には $N$ をそのまま渡す。

```cpp
auto row = stirling_second_row(4, 6);  // {0, 1, 7, 6, 1, 0, 0}
```

## 実装上の補足
$N>0$ のとき、$m=1+((N-1)\bmod (p-1))$ とおく。$0\le j\le K<p$ で $j^N\equiv j^m\pmod p$ なので、次の畳み込みで求められる。

$$
a_j=\frac{j^m}{j!},\qquad b_j=\frac{(-1)^j}{j!},\qquad S(N,k)\equiv (a*b)_k \pmod p
$$

$N=0$ なら先頭だけが 1 の列を返す。$1\le m\le 64$ では漸化式を使う。
NTT の変換長を半分にしたときに高次の項が折り返す範囲が狭ければ、その範囲の係数だけ直接計算する。
変換用の配列を 1 本、スレッドごとに保持する。容量はこれまでに使った最大の変換長で決まる。
