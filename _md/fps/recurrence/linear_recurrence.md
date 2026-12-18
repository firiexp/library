---
title: 線形漸化式(Linear Recurrence)
documentation_of: //fps/recurrence/linear_recurrence.cpp
---

## 説明
線形漸化式

$$
a_n = c_0 a_{n-1} + c_1 a_{n-2} + \cdots + c_{k-1} a_{n-k}
$$

の指定した項や連続する区間の値を求める。mod は `fps/core/ntt.cpp` の `ntt_mod`（既定値 $998244353$）に従う。

## できること
漸化式の次数を $k$、入力列の長さを $N$ とする。

- `mint linear_recurrence(const vector<mint>& a, const vector<mint>& c, long long n)`
  初項 `a` と係数 `c` から第 `n` 項を返す。$O(k\log k\log n)$
- `mint linear_recurrence(const vector<mint>& a, long long n)`
  Berlekamp-Massey で `a` の最小線形漸化式を推定し、第 `n` 項を返す。$O(N^2+k\log k\log n)$
- `vector<mint> linear_recurrence_range(const vector<mint>& a, const vector<mint>& c, long long s, int m)`
  初項 `a` と係数 `c` を使い、第 $s$ 項から第 $s+m-1$ 項までを順に返す。$m=0$ なら空配列を返す。$O(k\log k\log s+(k+m)\log(k+m))$

## 使い方
係数を指定する場合は、漸化式の次数 $k$ 項分の初項を渡す。
自動推定には想定する次数の 2 倍以上の項を渡す。

```cpp
auto block = linear_recurrence_range({0, 1}, {1, 1}, 5, 4);  // {5, 8, 13, 21}
```

## 実装上の補足
mod を変える場合は `ntt.cpp` の `ntt_mod`・`ntt_root` と `mint` の mod をそろえる（$k+m$ の上限 $2^{22}$ まで扱うには $2^{23} \mid (p-1)$ が必要）。
`linear_recurrence_range` は特性多項式による $x^s$ の剰余と中間積で連続する項をまとめて求める。
