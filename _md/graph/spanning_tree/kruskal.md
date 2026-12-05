---
title: 最小全域木(Kruskal法)
documentation_of: //graph/spanning_tree/kruskal.cpp
---

## 説明
重み付き無向グラフの最小全域木を求める。

## できること
頂点数を $N$、辺数を $M$ とする。

- `KruskalEdge<T>(int from, int to, T cost, int idx = -1)`
  頂点 `from` と `to` を結ぶ重み `cost` の辺を作る。$O(1)$
- `KruskalResult<T> kruskal(int n, vector<KruskalEdge<T>> edges)`
  最小全域木が存在すれば `exists = true`、重みの総和を `cost`、採用順の辺番号列を `edge_id` にして返す。同じ重みの辺は辺番号の小さい順に調べる。$O(N+M\log M)$

## 使い方
```cpp
vector<KruskalEdge<long long>> edges = { {0, 1, 5}, {0, 2, 1}, {1, 2, 2} };
auto res = kruskal(3, edges);
auto cost = res.cost;    // 3
auto ids = res.edge_id;  // {1, 2}
```
