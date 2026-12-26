---
title: 無向グラフの LowLink 探索
documentation_of: //graph/internal/lowlink_dfs.cpp
---

## 説明
`LowLink`、`TwoEdgeConnectedComponents`、`BiconnectedComponents`、`BlockCutTree`、`EdgeFailureConnectivity`、`VertexFailureConnectivity` が使う内部部品。
明示的なスタックで無向グラフを深さ優先探索し、訪問順、親、LowLink の値を求める。

## 実装上の補足
`LowLink`、`VertexFailureConnectivity` は CSR に辺番号を格納し、親から来た辺を番号で区別する。
`TwoEdgeConnectedComponents`、`BiconnectedComponents`、`EdgeFailureConnectivity` は CSR に隣接頂点を格納し、親に戻る辺を 1 本だけ読み飛ばす。
