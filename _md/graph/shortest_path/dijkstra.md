---
title: Dijkstra法
documentation_of: //graph/shortest_path/dijkstra.cpp
---

## 説明
辺重みが非負のグラフで最短距離と最短路を求める。

## できること
頂点数を $V$、辺数を $E$、復元する経路の辺数を $L$ とする。未到達の距離は `INF<T>`。

- `vector<T> dijkstra(s, g)`
  隣接リスト `g` 上で、始点 `s` から各頂点への最短距離を返す。$O((V+E)\log(V+E))$
- `vector<T> dijkstra_from_distances(initial, g)`
  長さ $V$ の初期距離 `initial` から最短距離を求める。初期値は負でもよく、始点にしない場合は `INF<T>` を指定する。$O((V+E)\log(V+E))$
- `DijkstraResult<T> dijkstra_restore(s, g)`
  隣接リスト `g` 上で、始点 `s` からの最短距離と経路復元用の結果を返す。$O((V+E)\log(V+E))$
- `DijkstraEdgeResult<T> dijkstra_restore(s, n, edges)`
  頂点数 `n` と有向辺列 `edges` から、辺 ID 付きで最短路を復元できる結果を返す。$O((V+E)\log(V+E))$

### `DijkstraResult<T>` / `DijkstraEdgeResult<T>`
```cpp
template<class T>
struct DijkstraResult {
    vector<T> dist;            // dist[v]: 最短距離（未到達は INF<T>）
    vector<int> parent;        // parent[v]: 最短路上の直前の頂点（始点・未到達は -1）
    vector<int> path_to(int t) const;
};

template<class T>
struct DijkstraEdgeResult : DijkstraResult<T> {
    vector<int> parent_edge;   // parent_edge[v]: 直前の辺の ID（始点・未到達は -1）
    vector<int> edge_path_to(int t) const;
};
```

- `r.path_to(t)`
  始点から `t` までの頂点列を両端を含めて返す。範囲外または未到達なら空。$O(L)$
- `r.edge_path_to(t)`
  始点から `t` までに通る辺の ID 列（`edges` の添字）を返す。範囲外・始点・未到達なら空。$O(L)$

## 使い方
隣接リスト `g[u]` には `edge<T>(to, cost)` を並べる。

```cpp
vector<vector<edge<long long>>> g(3);
g[0].emplace_back(1, 2);
g[1].emplace_back(2, 3);

auto dist = dijkstra(0, g);                          // {0, 2, 5}
DijkstraResult<long long> r = dijkstra_restore(0, g);
vector<int> path = r.path_to(2);                     // {0, 1, 2}
```

多始点では始点候補だけに初期費用を設定する。`std::move(initial)` を渡すと配列を再利用できる。

```cpp
vector<long long> initial = {0, -2, INF<long long>};
auto cost = dijkstra_from_distances(std::move(initial), g);  // {0, -2, 1}
```

平行辺を区別したいときは、始点・終点・重みを持つ `vector<edge<T>>` を渡す。

```cpp
vector<edge<long long>> edges = { {0, 1, 8}, {0, 1, 2}, {1, 2, 3} };
DijkstraEdgeResult<long long> route = dijkstra_restore(0, 3, edges);
int id = route.parent_edge[1];            // 1
vector<int> ids = route.edge_path_to(2);  // {1, 2}
```
