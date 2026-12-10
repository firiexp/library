---
title: CSR 隣接表の構築
documentation_of: //graph/internal/csr.cpp
---

## 説明
`SCC`、`TwoSAT`、`DominatorTree`、`LowLink`、`TwoEdgeConnectedComponents` が使う内部部品。各頂点の隣接先や辺 ID を連続した区間に格納する。

## 実装上の補足
有向グラフ（順方向・逆方向）の隣接先と、無向グラフの辺 ID に対応する。辺配列を後ろから詰めるため、各頂点の区間には辺が入力順に並ぶ。
