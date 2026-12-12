---
title: 区間の部分集合による XOR の最大化
documentation_of: //math/gf2/range_xor_max.cpp
---

## 説明
配列の指定区間から任意個の要素を選び、初期値との XOR を最大化する。複数クエリをオフラインでまとめて処理する。

## できること
配列の長さを $N$、クエリ数を $Q$ とする。`T` は `bool` 以外の符号なし整数型とし、ビット数を $B$ とする。

- `vector<T> range_xor_max(const vector<T> &a, const vector<tuple<int, int, T>> &queries)`
  各クエリ `(l, r, x)` に対し、区間 $[l, r)$ から 0 個以上選んだ要素と `x` の XOR の最大値を入力順に返す。$0 \le l \le r \le N$ とする。$O((N + Q)B)$

## 使い方
```cpp
vector<unsigned> a = {3, 5, 2};
auto ans = range_xor_max(a, { {0, 3, 1}, {1, 2, 2} }); // {7, 7}
```

## 実装上の補足
クエリを右端ごとにまとめ、配列の左から順に XOR 基底を更新する。
最上位ビットが同じ基底は添字が大きい方を残すことで、左端以降の行だけで区間の基底が得られる。
