---
title: CSR 隣接表の強連結成分分解
documentation_of: //graph/internal/scc_decompose.cpp
---

## 説明
CSR 形式の有向グラフを強連結成分に分解する内部部品。`SCC` と `count_directed_spanning_trees` で使う。

## 実装上の補足
`start[v]` 以上 `start[v+1]` 未満の添字で `elist` から頂点 $v$ の隣接先を取り出す。
明示的なスタックで Tarjan 法を実行し、各頂点の成分番号をトポロジカル順に付ける。
頂点数を $N$、辺数を $M$ とすると、時間 $O(N+M)$、作業領域 $O(N)$。
