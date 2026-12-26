---
title: 無向閉路検出(Undirected Cycle Detection)
documentation_of: //graph/basic/cycle_detection_undirected.cpp
---

## 説明
無向グラフからサイクルを 1 つ見つける。
自己ループと多重辺も扱える。

## できること
頂点数を $N$ とする。

- `CycleDetectionUndirectedResult cycle_detection_undirected(const vector<pair<int, int>>& edges, int n)`
  サイクルの頂点列と辺番号列を返す。サイクルがなければ 2 つの空配列を返す。時間・追加領域ともに $O(N)$

## 使い方
辺番号 `i` の両端を `edges[i] = {u, v}` として渡す。
返る `vertices` と `edge_ids` は同じ長さで、`edge_ids[i]` が `vertices[i]` と次の頂点を結ぶ。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 0} };
auto res = cycle_detection_undirected(edges, 3);
// res.vertices, res.edge_ids の長さは 3（閉路がなければ空）
```

## 実装上の補足
辺を先頭から最大 $N$ 本取り、深さ優先探索でサイクルを探す。
自己ループは長さ $1$、同じ頂点対を結ぶ 2 本の辺は長さ $2$ のサイクルになる。
