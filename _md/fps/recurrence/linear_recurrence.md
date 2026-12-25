---
title: 線形漸化式(Linear Recurrence)
documentation_of: //fps/recurrence/linear_recurrence.cpp
---

## 説明
線形漸化式

$$
a_n = c_0 a_{n-1} + c_1 a_{n-2} + \cdots + c_{k-1} a_{n-k}
$$

の第 $n$ 項を求める。mod は `fps/core/ntt.cpp` の `ntt_mod`（既定値 $998244353$）に従う。

## できること
漸化式の次数を $k$、入力列の長さを $N$ とする。$n$ は $0$ 以上とし、$n<N$ なら `a[n]` をそのまま返す。

- `mint linear_recurrence(const vector<mint>& a, const vector<mint>& c, long long n)`
  初期値 `a` と係数 `c` から第 $n$ 項を返す。$O(k\log k\log n)$
- `mint linear_recurrence(const vector<mint>& a, long long n)`
  Berlekamp-Massey 法で `a` の最小線形漸化式を推定し、第 $n$ 項を返す。$O(N^2+k\log k\log n)$

## 使い方
係数を指定する場合は先頭 $k$ 項を渡す。自動推定には想定する次数の $2$ 倍以上の項を渡す。
既定の mod では $k+1\le 2^{22}$ とする。

```cpp
mint x = linear_recurrence({0, 1}, {1, 1}, 10);
```

この例ではフィボナッチ数列の第 $10$ 項 $55$ を得る。連続する項をまとめて求める場合は `fps/recurrence/linear_recurrence_range.cpp` を読み込む。

## 実装上の補足
mod を変える場合は `ntt.cpp` の `ntt_mod`・`ntt_root` と `mint` の mod をそろえる。$k+1$ の上限は `1 << (NTT::max_base - 1)` となる。
