---
title: 静的区間の転倒数
documentation_of: //datastructure/range_statistics/static_range_inversions.cpp
---

## 説明
更新のない配列について、複数の区間の転倒数をまとめて求める。

## できること
配列 `a` の長さを $N$、`ranges` の区間数を $Q$ とする。

- `vector<long long> static_range_inversions(const vector<T>& a, const vector<pair<int, int>>& ranges)`
  各区間 $[l, r)$ について、$l \le i < j < r$ かつ $a_i > a_j$ を満たす組の個数を入力順に返す。時間 $O(N\sqrt N + N\sqrt Q + Q)$、領域 $O(N + Q)$。配列が単調なら時間 $O(N + Q)$

## 使い方
`T` には `<` で比較できる型を使う。区間は 0 始まりの半開区間 $[l, r)$ で指定する。

```cpp
vector<int> a = {3, 1, 2, 1};
auto ans = static_range_inversions(a, { {0, 3}, {1, 4} }); // {2, 1}
```

## 実装上の補足
Mo 法の端点移動をまとめ、平方分割で値ごとの個数を求める（Mo Secondary Offline）。
端点の総移動量が少ないときは BIT で直接更新する。広義単調減少の配列では、区間内の全組から値が等しい組を引く。
