---
title: 静的区間の転倒数
documentation_of: //datastructure/range_statistics/static_range_inversions.cpp
---

## 説明
更新のない配列について、複数の区間の転倒数をまとめて求める。

## できること
配列長を $N$、区間数を $Q$ とする。

- `vector<long long> static_range_inversions(const vector<T>& a, const vector<pair<int, int>>& ranges)`
  各区間 $[l,r)$ で $l \le i < j < r$ かつ $a_i > a_j$ を満たす組の数を入力順に返す。$O(N\sqrt{Q}\log N + Q\log Q)$

## 使い方
`T` には `<` で比較できる型を使う。区間は 0 始まりで指定する。

```cpp
vector<int> a = {3, 1, 2, 1};
auto ans = static_range_inversions(a, { {0, 3}, {1, 4} });
```

`ans` は `{2, 1}` となる。
