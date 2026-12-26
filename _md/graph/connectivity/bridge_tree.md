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
  橋木で成分 `k` に隣接する成分の番号列
- `nodes[k]`
  成分 `k` に含まれる元の頂点を番号の昇順に並べた列
- `edges`
  橋木の辺の列。各要素は成分番号の組
- `id[v]`
  元頂点 `v` が属する成分番号

`nodes[k]` と `component_vertices(k)` は `auto` で受け取る。
範囲 `for`、`size()`、`operator[]` などを使える。再構築すると以前の範囲は無効になる。
