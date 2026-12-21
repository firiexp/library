---
title: 部分和を作る添字列の復元
documentation_of: //dp/subset_sum_restore.cpp
---

## 説明
非負整数列から和が目標値になる部分集合を 1 つ選び、その添字列を返す。

## できること
`weights` の長さを $N$、目標値 `target` を $T$ とする。各重みと $T$ は非負とする。
$T$ 以下の重みの総和を $S$、ワード幅を $w = 64$ とする。

- `optional<vector<int>> subset_sum_restore(const vector<int>& weights, int target)`
  和が $T$ になる相異なる添字を昇順で返す。解がなければ `nullopt` を返す。時間 $O(N+T+\min(N,\sqrt S)T/w)$、領域 $O(T)$

## 使い方
```cpp
vector<int> weights = {3, 5, 3};
auto ids = subset_sum_restore(weights, 6);     // {0, 2}
auto missing = subset_sum_restore(weights, 4); // nullopt
```

## 実装上の補足
同じ正の重みが 3 個以上あるときは 1 個を残して 2 個を 2 倍の重みに繰り上げ、累計が倍増するごとに保留分を bitset DP へ反映する。
初めて到達した和に更新時の重みを記録し、復元時は元の未使用要素を優先して消費し、不足分だけ半分の重み 2 個へ分解する。
