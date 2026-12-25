---
title: 動的グラフの辺の生存区間
documentation_of: //graph/internal/edge_timeline.cpp
---

## 説明
`OfflineDynamicConnectivity` と `DynamicGraphVertexAddComponentSum` が使う内部部品。
多重辺は端点の組ごとに本数を数える。0 本から 1 本になった時刻を生存区間の始点、1 本から 0 本になった時刻を終点とする。
生存区間を時間セグメント木に登録し、各時刻に有効な辺を DFS でたどる。

## 実装上の補足
`build(true)` では、削除されずに残った辺を端点の辞書順に基数ソートする。
`build(false)` では整列を省く。

生存区間の左端を始点とする最長の節点区間を調べる。
その区間が生存区間に収まる間は、辺を登録して左端を進める。
残りは右端を終点とする最長の節点区間から順に登録する。
各区間の処理時間は、登録する節点が $k$ 個なら $O(k+1)$ となる。
