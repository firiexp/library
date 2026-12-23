---
title: CSR 隣接表の構築
documentation_of: //graph/internal/csr.cpp
---

## 説明
各頂点の隣接先や辺 ID を連続した区間に格納する内部部品。次のライブラリで使う。

- 有向グラフは `SCC`、`offline_reachability`、`TwoSAT`、`DominatorTree`、`cycle_detection_directed`
- 無向グラフは `randomized_chromatic_bounds`、`LowLink`、`TwoEdgeConnectedComponents`、`three_edge_connected_components`、`BiconnectedComponents`、`BlockCutTree`、`VertexFailureConnectivity`、`recognize_chordal`、`chordal_coloring`、`chordal_independent_set`
- 木は `HeavyLightDecomposition`、`LCA`、`SchieberVishkinLCA`、`subtree_ranges`、`ReRooting`、`RangeContourSum`、`RangeContourAdd`

## 実装上の補足
有向グラフでは順方向と逆方向を選べる。`CSRKind::directed` は隣接先を、`CSRKind::directed_edge_ids` は辺 ID を入力順に格納する。
無向グラフでは各辺の両端に、`CSRKind::undirected` なら相手の頂点を、`CSRKind::undirected_edge_ids` なら辺 ID を入力順に格納する。
