---
title: CSR 隣接表の構築
documentation_of: //graph/internal/csr.cpp
---

## 説明
`SCC`、`TwoSAT`、`DominatorTree`、`cycle_detection_directed`、`randomized_chromatic_bounds`、`LowLink`、`TwoEdgeConnectedComponents`、`BiconnectedComponents`、`VertexFailureConnectivity`、`HeavyLightDecomposition`、`LCA`、`SchieberVishkinLCA`、`subtree_ranges`、`ReRooting`、`RangeContourSum`、`RangeContourAdd` が使う内部部品。各頂点の隣接先や辺 ID を連続した区間に格納する。

## 実装上の補足
有向グラフでは順方向と逆方向を選べる。`CSRKind::directed` は隣接先を、`CSRKind::directed_edge_ids` は辺 ID を入力順に格納する。
無向グラフでは各辺の両端に、`CSRKind::undirected` なら相手の頂点を、`CSRKind::undirected_edge_ids` なら辺 ID を入力順に格納する。
