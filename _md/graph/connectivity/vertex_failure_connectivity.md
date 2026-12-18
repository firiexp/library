---
title: 頂点除去後の連結判定
documentation_of: //graph/connectivity/vertex_failure_connectivity.cpp
---

## 説明
無向グラフで、指定した頂点を除いたときの連結性と連結成分の頂点数を調べる。

## できること
頂点数を $V$、辺数を $E$ とする。

- `VertexFailureConnectivity g(n)`
  `n` 頂点のグラフを作る。$O(V)$
- `VertexFailureConnectivity g(const vector<vector<int>>& adj)`
  [隣接リスト](../../guides/connectivity.html)から構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。$O(V+E)$
- `void add_edge(int u, int v)`
  無向辺を追加する。自己ループと多重辺も受け付ける。償却 $O(1)$
- `void build()`
  全連結成分を前処理する。$O(V+E)$
- `bool connected_without_vertex(int u, int v, int x) const`
  頂点 `x` を除いたグラフで `u` と `v` が連結なら `true`。端点が `x` なら `false`。$O(\log V)$
- `int component_size_without_vertex(int u, int x) const`
  頂点 `x` を除いたグラフで、`u` が属する連結成分の頂点数を返す。`u == x` なら `0`。$O(\log V)$
- `bool is_cut_vertex(int v) const`
  頂点 `v` が関節点なら `true` を返す。$O(1)$

## 使い方
`add_edge` で辺を追加したら、クエリの前に `build()` を呼ぶ。

```cpp
VertexFailureConnectivity g(4);
g.add_edge(0, 1);
g.add_edge(1, 2);
g.build();
int size = g.component_size_without_vertex(0, 1);     // 1
bool connected = g.connected_without_vertex(0, 2, 1);  // false
```

## 実装上の補足
ブロックカット木を HL 分解し、除去頂点がパスに含まれるかの判定と部分木サイズの計算を行う。
