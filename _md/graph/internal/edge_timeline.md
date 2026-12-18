---
title: 動的グラフの辺の生存区間
documentation_of: //graph/internal/edge_timeline.cpp
---

## 説明
`OfflineDynamicConnectivity` と `DynamicGraphVertexAddComponentSum` が使う内部部品。
多重辺は端点の組ごとに本数を数える。0 本から 1 本になった時刻を生存区間の始点、1 本から 0 本になった時刻を終点とする。
生存区間を時間セグメント木に登録し、各時刻に有効な辺を DFS でたどる。
