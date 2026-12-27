---
title: 有向閉路検出(Directed Cycle Detection)
documentation_of: //graph/directed/cycle_detection_directed.cpp
---

## 説明
有向グラフの閉路を 1 つ求める。

## できること
頂点数を $N$、辺数を $M$ とする。閉路がなければ、頂点列も辺番号列も空になる。

- `vector<int> cycle_detection_directed(const vector<pair<int, int>>& edges, int n)`
  辺列から、閉路をたどる順に辺番号を返す。時間・追加領域ともに $O(N+M)$
- `vector<int> cycle_detection_directed_vertices(const vector<vector<int>>& g)`
  隣接リストから、閉路をたどる順に頂点を返す。$O(N+M)$
- `CycleDetectionDirectedResult cycle_detection_directed_with_edges(const vector<vector<pair<int, int>>>& g)`
  各辺を `(行き先, 辺番号)` で表した隣接リスト $g$ を引数にする。閉路をたどる順に頂点列 `vertices` と辺番号列 `edge_ids` を返す。$O(N+M)$
- `vector<int> cycle_detection_directed(const vector<vector<pair<int, int>>>& g)`
  辺番号付きの隣接リストを引数にする。閉路をたどる順に辺番号を返す。$O(N+M)$

## 使い方
辺番号 `i` の有向辺 $u \to v$ を `edges[i] = {u, v}` として `cycle_detection_directed(edges, n)` に渡す。

頂点列だけが必要なら `g[u]` に行き先 `v` を入れて `cycle_detection_directed_vertices(g)` を呼ぶ。
辺番号も使う場合は `g[u]` に `(v, edge_id)` を入れて `cycle_detection_directed(g)` または `cycle_detection_directed_with_edges(g)` を呼ぶ。
`edge_id` には負の数も使える。
`cycle_detection_directed_with_edges(g)` の返り値では、`edge_ids[i]` が `vertices[i]` から次の頂点へ向かう辺の番号を表し、最後の辺は `vertices[0]` へ戻る。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 0} };
vector<int> edge_ids = cycle_detection_directed(edges, 3);  // {0, 1, 2}

vector<vector<int>> g = { {1}, {2}, {0} };
vector<int> verts = cycle_detection_directed_vertices(g);   // {0, 1, 2}
```

## 実装上の補足
反復の深さ優先探索で、頂点ごとに次に読む辺の位置と訪問状態を同じ配列に記録する。
辺列を渡す場合は辺数を `INT_MAX` 以下に、隣接リストを渡す場合は各頂点の出次数を `UINT_MAX` 未満にする。
