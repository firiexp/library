---
title: 二辺連結成分分解(Two-Edge-Connected Components)
documentation_of: //graph/connectivity/twoedgeconnectedcomponents.cpp
---

## 説明
無向グラフから橋を取り除いたときの連結成分を求める。非連結グラフや多重辺も扱う。

## できること
頂点数を $V$、辺数を $E$ とする。自己ループを含めて $2E$ が `int` に収まる必要がある。

- `TwoEdgeConnectedComponents g(n)`
  `n` 頂点のグラフを作る。$O(V)$
- `TwoEdgeConnectedComponents g(const vector<vector<int>>& adj)`
  隣接リストから構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。辺番号は[隣接リストの走査順](../../guides/connectivity.html)に 0 から付ける。$O(V+E)$
- `int add_edge(int u, int v)`
  無向辺を追加し、0 始まりの追加順の辺番号を返す。自己ループにも番号を付ける。償却 $O(1)$
- `int build()`
  二辺連結成分を求め、成分数を返す。各成分に含まれる最小の頂点番号が小さい順に、成分番号を0から付ける。時間・領域 $O(V+E)$
- `bool is_bridge_edge(int edge_id) const`
  辺番号 `edge_id` の辺が橋なら `true`。$O(1)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた 2 頂点 `u`, `v` 間の辺が橋なら `true`。$O(1)$
- `id[v]`
  頂点 `v` が属する成分の番号
- `out[c]`
  成分 `c` の頂点を番号の昇順に並べた列
- `auto component_vertices(int c) const`
  `out[c]` と同じ読み取り専用の範囲を返す。$O(1)$
- `int component_id(int v) const`
  頂点 `v` が属する二辺連結成分の番号を返す。$O(1)$

## 使い方
`build()` を呼び、`g.out[g.id[v]]` で頂点 `v` と同じ成分の頂点を列挙する。
`g.out[c]` と `g.component_vertices(c)` は `auto` で受け取る。
範囲 `for`、`size()`、`operator[]` などを使える。再構築すると以前の範囲は無効になる。

```cpp
TwoEdgeConnectedComponents g(3);
g.add_edge(0, 1);
g.add_edge(0, 1);
int e = g.add_edge(1, 2);
int count = g.build();              // 2
bool bridge = g.is_bridge_edge(e);  // true
auto vs = g.component_vertices(0);  // {0, 1}
```
