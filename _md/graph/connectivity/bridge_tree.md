---
title: 橋木(Bridge Tree)
documentation_of: //graph/connectivity/bridge_tree.cpp
---

## 説明
無向グラフの二辺連結成分を縮約して、橋だけを辺に持つ森を作る。

## できること
元グラフの頂点数を $V$、辺数を $E$ とする。

- `BridgeTree g(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `BridgeTree g(const vector<vector<int>>& adj)`
  [隣接リスト](../../guides/connectivity.html)から構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。$O(V+E)$
- `void add_edge(int u, int v)`
  無向辺を追加する。償却 $O(1)$
- `int build()`
  bridge tree を構築し、成分数を返す。$O(V+E)$
- `const vector<int>& component_vertices(int c) const`
  成分 `c` の頂点列を参照する。$O(1)$
- `int component_id(int v) const`
  頂点 `v` が属する二辺連結成分の番号を返す。$O(1)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた頂点 `u` と `v` の間の辺が橋なら `true` を返す。$O(1)$

## 使い方
`build()` 後は `tree`、`nodes`、`edges`、`id` を参照する。

- `tree[k]`
  bridge tree 上で成分 `k` に隣接する成分番号列
- `nodes[k]`
  成分 `k` に含まれる元グラフ頂点集合
- `edges`
  bridge tree の辺集合。各要素は成分番号の組
- `id[v]`
  元頂点 `v` が属する成分番号
