---
title: Dijkstra法(Radix Heap)
documentation_of: //graph/shortest_path/dijkstra_radix_heap.cpp
---

## 説明
辺重みが非負整数のグラフで、Radix Heap を使って単一始点最短路を求める。

## できること
頂点数を $V$、辺数を $E$、距離の型のビット数を $B$ とする。

- `vector<T> dijkstra_radix_heap(s, g)`
  隣接リスト `g` 上で、始点 `s` から各頂点への最短距離を返す。`T` は `int` または `long long`、未到達は `INF<T>`。$O(V+EB)$

## 使い方
```cpp
vector<vector<edge<int>>> g(3);
g[0].emplace_back(1, 5);
g[1].emplace_back(2, 0);
auto dist = dijkstra_radix_heap(0, g);
```
