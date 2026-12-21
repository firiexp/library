---
title: CSR 隣接表の構築
documentation_of: //graph/internal/csr.cpp
---

## 説明
`SCC`、`TwoSAT`、`DominatorTree`、`LowLink`、`TwoEdgeConnectedComponents`、`HeavyLightDecomposition`、`LCA`、`SchieberVishkinLCA`、`subtree_ranges`、`RangeContourSum`、`RangeContourAdd` が使う内部部品。各頂点の隣接先や辺 ID を連続した区間に格納する。

## 実装上の補足
有向グラフでは順方向または逆方向の隣接先を格納する。
無向グラフでは各辺の両端に、`CSRKind::undirected` なら相手の頂点、`CSRKind::undirected_edge_ids` なら辺 ID を格納する。
辺配列を後ろから詰めるため、各頂点の区間には辺が入力順に並ぶ。
