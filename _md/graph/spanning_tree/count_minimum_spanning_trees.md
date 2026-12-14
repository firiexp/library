---
title: 無向グラフの最小全域木数
documentation_of: //graph/spanning_tree/count_minimum_spanning_trees.cpp
---

## 説明
無向グラフで、最小全域木の個数を求める。
平行辺はそれぞれ別の辺として数え、自己ループは無視する。

## できること
頂点数を $N$、辺数を $M$ とする。連結にならない程度に連結な頂点を縮約した後に残る連結成分の頂点数を $k_1, k_2, \ldots$ とする。

- `mint count_minimum_spanning_trees(int n, vector<KruskalEdge<T>> edges)`
  最小全域木の個数を返す。時間 $O(N + M\log M + \sum_i k_i^3)$、領域 $O(N + M + \max_i k_i^2)$

## 使い方
`n` は 1 以上とし、`KruskalEdge<T>` に両端の頂点番号（0 始まり）とコストを渡す。

```cpp
vector<KruskalEdge<int>> edges{ {0, 1, 1}, {1, 2, 2}, {2, 0, 2} };
mint count = count_minimum_spanning_trees(3, edges);  // 2
```
