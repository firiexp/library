---
layout: page
title: 無向グラフの連結性と入力形式
---

# 無向グラフの連結性と入力形式

## グラフの渡し方
辺を順に追加したり、構築後に繰り返しクエリを処理したりする場合は、頂点数を渡してクラスを初期化し、`add_edge(u, v)` で無向辺を 1 本ずつ追加してから `build()` を呼ぶ。
辺を追加して結果を更新するには、もう一度 `build()` を呼ぶ。
すでに隣接リストがあれば、下表の 7 クラスではコンストラクタに渡すだけで構築まで済む。

隣接リストは `vector<vector<int>>` で、頂点番号は 0 始まりとする。無向辺は両端のリストに 1 回ずつ、自己ループは同じリストに 2 回入れる。
辺番号が必要な場合は、頂点番号の小さい側から隣接リストを走査した順に 0 から数える。自己ループは同じ頂点での奇数回目の出現を数える。
入力時の辺番号を使いたいときは `add_edge` を使う。

## 結果の読み方
| クラス | 求めるもの | 結果の参照例 |
|---|---|---|
| [`LowLink`](../graph/connectivity/lowlink.cpp.html) | 橋と関節点 | `bridge`、`articulation` |
| [`TwoEdgeConnectedComponents`](../graph/connectivity/twoedgeconnectedcomponents.cpp.html) | 橋を除いた後の成分 | `component_id(v)` |
| [`BridgeTree`](../graph/connectivity/bridge_tree.cpp.html) | 二辺連結成分を縮約した森 | `tree[component_id(v)]` |
| [`BiconnectedComponents`](../graph/connectivity/biconnected_components.cpp.html) | 二重連結成分 | `component_ids()` |
| [`BlockCutTree`](../graph/connectivity/block_cut_tree.cpp.html) | 二重連結成分と関節点を結ぶ森 | `tree[id[v]]` |
| [`EdgeFailureConnectivity`](../graph/connectivity/edge_failure_connectivity.cpp.html) | 辺を 1 本除いた後の連結性 | `connected_without_edge(u, v, e)` |
| [`VertexFailureConnectivity`](../graph/connectivity/vertex_failure_connectivity.cpp.html) | 頂点を 1 つ除いた後の連結性 | `connected_without_vertex(u, v, x)` |

二辺連結成分では各頂点が 1 成分だけに属する。二重連結成分では関節点が複数の成分に属するので、`auto ids = g.component_ids();` で全頂点の所属先をまとめて求め、`ids[v]` を参照する。
どちらの分解でも `component_vertices(c)` で成分 `c` の頂点列を参照できる。

```cpp
vector<vector<int>> adj{ {1, 1}, {0, 0, 2}, {1}, {} };
BridgeTree tree(adj);
bool bridge = tree.is_bridge(1, 2);  // true
BlockCutTree blocks(adj);
auto ids = blocks.component_ids();
int count = ids[1].size();  // 2
```
