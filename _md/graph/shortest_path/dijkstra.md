---
title: Dijkstra法
documentation_of: //graph/shortest_path/dijkstra.cpp
---

## 説明
辺重みが非負のグラフで最短距離と最短路を求める。

## できること
頂点数を $V$、辺数を $E$、復元する経路の辺数を $L$ とする。

辺重みと距離の型を `T` とする。有限の初期距離と最短距離は `T` に収まり、未到達を表す `INF<T>` より小さい必要がある。最短路が複数ある場合は、そのうちの 1 本を復元する。
以下の計算量は既定のヒープを使う場合のもの。

- `vector<T> dijkstra(s, g)`
  隣接リスト `g` 上で、始点 `s` から各頂点への最短距離を返す。時間 $O(V+E\log V)$、領域 $O(V)$
- `vector<T> dijkstra_from_distances(initial, g)`
  長さ $V$ の初期距離 `initial` から最短距離を求める。初期値は負でもよく、始点にしない場合は `INF<T>` を指定する。時間 $O((V+E)\log V)$、領域 $O(V)$
- `DijkstraResult<T> dijkstra_restore(s, g)`
  隣接リスト `g` 上で、各頂点について、始点 `s` からの最短距離と最短路で直前に通る頂点を返す。時間 $O(V+E\log V)$、領域 $O(V)$
- `DijkstraEdgeResult<T> dijkstra_restore(s, n, edges)`
  頂点数 `n` と有向辺列 `edges` を受け取り、始点 `s` から各頂点への最短距離、直前の頂点と辺 ID を返す。辺数の上限は `INT_MAX`。時間 $O(V+E\log V)$、領域 $O(V+E)$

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
`T` にはコピーと代入、`T(0)`、`+`、`<`、`<=`、`>=`、`==` が必要。`dijkstra_from_distances` では `!=` も使う。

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

多重辺を区別したいときは、始点・終点・重みを持つ `vector<edge<T>>` を渡す。

```cpp
vector<edge<long long>> edges = { {0, 1, 8}, {0, 1, 2}, {1, 2, 3} };
DijkstraEdgeResult<long long> route = dijkstra_restore(0, 3, edges);
int id = route.parent_edge[1];            // 1
vector<int> ids = route.edge_path_to(2);  // {1, 2}
```

辺列を渡す場合は `dijkstra_restore<T, Queue>(s, n, edges)` で優先度付きキューを指定できる。
`Queue` は既定構築で空になり、`size()` で要素数を返す型とする。
`emplace(d, v)` で距離と頂点の組を追加し、`top()` で距離が最小の組を返し、`pop()` でその組を取り除く。
`top()` の返り値の `first` が距離、`second` が頂点を表す。
他の最短路アルゴリズムとの使い分けは[最短路・マッチング・フローの選び方](../../guides/shortest_path_and_matching_guide.html)を参照。

## 実装上の補足
既定の 4 分ヒープでは、候補の半数以上が古くなると最新の候補だけでヒープを作り直す。
独自のキューでは古い候補も残るため、同じ頂点の候補を複数保持できる型を使う。
