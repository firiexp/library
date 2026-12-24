---
title: 線形漸化式の連続する項
documentation_of: //fps/recurrence/linear_recurrence_range.cpp
---

## 説明
線形漸化式
$$
a_n = c_0 a_{n-1} + c_1 a_{n-2} + \cdots + c_{k-1} a_{n-k}
$$
の第 $s$ 項から連続する $m$ 項を求める。

## できること
$k$ を漸化式の次数とする。

- `vector<mint> linear_recurrence_range(const vector<mint>& a, const vector<mint>& c, long long s, int m)`
  初期値 `a` と係数 `c` を使い、第 $s$ 項から第 $s+m-1$ 項までを順に返す。$m=0$ なら空配列を返す。時間 $O(k\log k\log s+(k+m)\log(k+m))$、追加領域 $O(k+m)$

## 使い方
`fps/recurrence/linear_recurrence_range.cpp` を読み込む。$k\ge 1$ とし、先頭 $k$ 項と係数 $k$ 個を渡す。
$s,m$ はともに $0$ 以上とする。$s+m-1$ が `long long` の上限を超えてもよい。
既定の mod $998244353$ では $k+m\le 2^{22}$ とする。mod を変えた場合の上限は `1 << (NTT::max_base - 1)` となる。

```cpp
auto block = linear_recurrence_range({0, 1}, {1, 1}, 5, 4);
```

この例ではフィボナッチ数列の第 $5$ 項から $4$ 項分の `{5, 8, 13, 21}` を得る。

## 実装上の補足
先頭 $k$ 項の母関数を $A(x)$、$Q(x)=1-\sum_{i=0}^{k-1} c_i x^{i+1}$ とする。積 $A(x)Q(x)$ の $k$ 次未満の項を取り除き、$-x^k Q(x)$ で割ると、第 $k$ 項以降の母関数が得られる。
初期値の範囲外で $1$ 項だけ求めるときは `nth_term` を使う。$s>k$ から複数項を求めるときは特性多項式による $x^s$ の剰余と中間積を使う。区間が次数に比べて長いときは、区間の先頭 $k$ 項を求めてから同じ漸化式で残りの項を計算する。
