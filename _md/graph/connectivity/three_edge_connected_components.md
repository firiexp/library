---
title: 三辺連結成分分解
documentation_of: //graph/connectivity/three_edge_connected_components.cpp
---

## 説明
無向多重グラフで、辺を2本までどのように取り除いても互いに到達できる頂点どうしを同じ成分にまとめる。

## できること
頂点数を $V$、辺数を $E$ とする。

- `ThreeEdgeConnectedComponents three_edge_connected_components(int n, const vector<pair<int, int>>& edges)`
  頂点 `0` から `n-1` の無向グラフを分解し、`{groups, id}` を返す。`edges` には自己ループや平行辺も含め、各辺の両端を1組ずつ渡す。時間・領域ともに $O(V+E)$
- `ThreeEdgeConnectedComponents::groups`
  成分ごとの頂点列（`vector<vector<int>>`）。`groups[c]` が 0 始まりの成分 `c` に属する頂点列を表す。
- `ThreeEdgeConnectedComponents::id`
  各頂点が属する 0 始まりの成分番号（`vector<int>`）。`id[v]` が頂点 `v` の成分番号を表す。

## 使い方
```cpp
vector<pair<int, int>> edges{
    {0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}, {3, 4}};
auto [groups, id] = three_edge_connected_components(5, edges);
int size = groups[id[0]].size();  // 4
bool same = (id[0] == id[4]);     // false
```
