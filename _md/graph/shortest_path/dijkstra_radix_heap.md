---
title: Dijkstra法(Radix Heap)
documentation_of: //graph/shortest_path/dijkstra_radix_heap.cpp
---

## 説明
辺重みが非負整数のグラフで、Radix Heap を使って単一始点最短路を求める。辺列を渡すと、最短路に含まれる頂点と辺も復元できる。

## できること
頂点数を $V$、辺数を $E$、距離の値を表すビット数を $B$、復元する経路の辺数を $L$ とする。
辺重みと距離の型 `T` には、`bool` を除く 64 ビット以下の整数型を使う。未到達は `INF<T>` で表す。

- `vector<T> dijkstra_radix_heap(s, g)`
  隣接リスト `g` 上で、始点 `s` から各頂点への最短距離を返す。時間 $O(V+B+EB)$、追加領域 $O(V+E+B)$
- `DijkstraEdgeResult<T> dijkstra_radix_heap_restore(s, n, edges)`
  頂点数 `n` と有向辺列 `edges` を受け取り、始点 `s` から各頂点への最短距離 `dist`、直前の頂点 `parent` と辺 ID `parent_edge` を返す。始点と未到達の頂点では `parent` と `parent_edge` はともに `-1`。時間 $O(V+B+EB)$、追加領域 $O(V+E+B)$

GCC・Clang 以外ではどちらも時間 $O(V+B+EB^2)$。

`dijkstra_radix_heap_restore` の返り値 `r` から最短路を 1 本復元できる。

- `r.path_to(t)`
  始点から `t` までの頂点列を両端を含めて返す。範囲外または未到達なら空。$O(L)$
- `r.edge_path_to(t)`
  始点から `t` までに通る辺の ID 列（`edges` の添字）を返す。範囲外・始点・未到達なら空。$O(L)$

## 使い方
有限の最短距離は `INF<T>` 未満とする。辺列を渡す場合、辺数の上限は `INT_MAX`。

```cpp
vector<vector<edge<int>>> g(3);
g[0].emplace_back(1, 5);
g[1].emplace_back(2, 0);
auto dist = dijkstra_radix_heap(0, g);

vector<edge<int>> edges = { {0, 1, 8}, {0, 1, 5}, {1, 2, 0} };
auto r = dijkstra_radix_heap_restore(0, 3, edges);
auto vertices = r.path_to(2);
auto ids = r.edge_path_to(2);
```
