---
title: 二辺連結成分分解(Two-Edge-Connected Components)
documentation_of: //graph/connectivity/twoedgeconnectedcomponents.cpp
---

## 説明
無向グラフから橋を取り除いたときの連結成分を求める。非連結グラフや多重辺も扱う。

## できること
頂点数を $V$、辺数を $E$ とする。

- `TwoEdgeConnectedComponents g(n)`
  `n` 頂点のグラフを作る。$O(V)$
- `TwoEdgeConnectedComponents g(const vector<vector<int>>& adj)`
  隣接リストから構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。辺番号は[隣接リストの走査順](../../guides/connectivity.html)に 0 から付ける。$O(V+E)$
- `int add_edge(int u, int v)`
  無向辺を追加し、0 始まりの追加順の辺番号を返す。自己ループにも番号を付ける。償却 $O(1)$
- `int build()`
  二辺連結成分を求め、成分数を返す。$O(V+E)$
- `bool is_bridge_edge(int edge_id) const`
  辺番号 `edge_id` の辺が橋なら `true`。$O(1)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた 2 頂点 `u`, `v` 間の辺が橋なら `true`。$O(1)$
- `id[v]`
  頂点 `v` が属する成分の番号
- `out[c]`
  成分 `c` の頂点列
- `const vector<int>& component_vertices(int c) const`
  成分 `c` の頂点列を参照する。$O(1)$
- `int component_id(int v) const`
  頂点 `v` が属する二辺連結成分の番号を返す。$O(1)$

## 使い方
`build()` の後、`out[id[v]]` で頂点 `v` と同じ成分の頂点を列挙できる。

```cpp
TwoEdgeConnectedComponents g(3);
g.add_edge(0, 1);
g.add_edge(0, 1);
int e = g.add_edge(1, 2);
int count = g.build();              // 2
bool bridge = g.is_bridge_edge(e);  // true
bool same = g.id[0] == g.id[1];     // true
```
