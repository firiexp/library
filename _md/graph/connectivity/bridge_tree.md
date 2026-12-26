---
title: 橋木(Bridge Tree)
documentation_of: //graph/connectivity/bridge_tree.cpp
---

## 説明
無向グラフの二辺連結成分を縮約して、橋だけを辺に持つ森を作る。

## できること
元グラフの頂点数を $V$、辺数を $E$ とする。自己ループを含めて $2E$ が `int` に収まる必要がある。

- `BridgeTree g(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `BridgeTree g(const vector<vector<int>>& adj)`
  [隣接リスト](../../guides/connectivity.html)から構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。$O(V+E)$
- `void add_edge(int u, int v)`
  無向辺を追加する。償却 $O(1)$
- `int build()`
  橋木を構築して成分数を返す。成分番号は[二辺連結成分分解](twoedgeconnectedcomponents.cpp.html)と同じ順に付ける。時間・領域 $O(V+E)$
- `auto component_vertices(int c) const`
  `nodes[c]` と同じ読み取り専用の範囲を返す。$O(1)$
- `int component_id(int v) const`
  頂点 `v` が属する二辺連結成分の番号を返す。$O(1)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた頂点 `u` と `v` の間の辺が橋なら `true` を返す。$O(1)$

## 使い方
`build()` 後は `tree`、`nodes`、`edges`、`id` を参照する。

- `tree[k]`
  橋木で成分 `k` に隣接する成分の番号を列挙する読み取り専用の範囲
- `nodes[k]`
  成分 `k` に含まれる元の頂点を番号の昇順に並べた列
- `edges`
  橋木の辺の列。各要素は DFS 木の親と子が属する成分番号の組で、子の頂点番号の昇順に並ぶ
- `id[v]`
  元頂点 `v` が属する成分番号

`tree[k]`、`nodes[k]`、`component_vertices(k)` は `auto` で受け取る。
範囲 `for`、`size()`、`operator[]` などを使える。再構築すると以前の範囲は無効になる。

```cpp
BridgeTree g(4);
g.add_edge(0, 1);
g.add_edge(1, 2);
g.add_edge(2, 0);
g.add_edge(2, 3);
int count = g.build();          // 2
auto neighbors = g.tree[0];     // {1}
auto vertices = g.nodes[0];     // {0, 1, 2}
```

## 実装上の補足
二辺連結成分を求めた後は、DFS 木で親に向かう辺だけを調べて橋を列挙する。
各成分の隣接先は1本の配列にまとめて格納する。
