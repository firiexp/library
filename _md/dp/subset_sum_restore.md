---
title: 部分和を作る添字列の復元
documentation_of: //dp/subset_sum_restore.cpp
---

## 説明
非負整数列から和が目標値になる部分集合を 1 つ選び、その添字列を返す。

## できること
`weights` の長さを $N$、目標値 `target` を $T$、ワード幅を $w = 64$ とする。各重みと $T$ は非負とする。

- `optional<vector<int>> subset_sum_restore(const vector<int>& weights, int target)`
  和が $T$ になる添字列を昇順で 1 つ返す。解がなければ `nullopt` を返す。時間 $O(NT / w + N + T)$、領域 $O(T)$

## 使い方
```cpp
vector<int> weights = {3, 5, 3};
auto ids = subset_sum_restore(weights, 6);     // {0, 2}
auto missing = subset_sum_restore(weights, 4); // nullopt
```

## 実装上の補足
64 ビット単位の bitset DP で到達可能な和を更新し、初めて到達した和に要素の添字を記録して復元する。
