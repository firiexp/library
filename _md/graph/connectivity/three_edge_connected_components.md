---
title: 三辺連結成分分解
documentation_of: //graph/connectivity/three_edge_connected_components.cpp
---

## 説明
無向多重グラフで、辺を2本までどのように取り除いても互いに到達できる頂点どうしを同じ成分にまとめる。

## できること
頂点数 `n` を $V$、辺数 `edges.size()` を $E$ とする。

- `ThreeEdgeConnectedComponents three_edge_connected_components(int n, const vector<pair<int, int>>& edges)`
  頂点 `0` から `n-1` の無向グラフを分解し、`{groups, id}` を返す。自己ループと平行辺も各辺の両端を 1 組ずつ渡す。
  $\min(E,4V)\leq 2^{30}-1$ とする。入力を除く領域は $O(V)$。時間は $O(V+E)$
- `ThreeEdgeConnectedComponents::groups`
  成分ごとの頂点列（`graph_detail::BlockList<int>`）。成分は最小の頂点番号の昇順に並ぶ。`groups[c]` で成分 `c` の頂点列を昇順の読み取り専用範囲として取得できる。$O(1)$
- `ThreeEdgeConnectedComponents::id`
  各頂点の成分番号（`vector<int>`）。`id[v]` で頂点 `v` の成分番号を 0 始まりで取得できる。$O(1)$

## 使い方
`groups` と `groups[c]` はどちらも範囲 `for` で走査できる。頂点列の参照は `groups` が保持する配列が有効な間だけ使える。

```cpp
vector<pair<int, int>> edges{
    {0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}, {3, 4}};
auto [groups, id] = three_edge_connected_components(5, edges);
int size = groups[id[0]].size();  // 4
bool same = (id[0] == id[4]);     // false
```

## 実装上の補足
CSR 隣接表を深さ優先探索し、三辺連結な頂点をまとめる。
辺が多いときは辺を共有しない 3 つの森を作り、3 番目の森でつながる頂点を先に縮約する。
縮約後も辺が多ければ、辺を分けて分解と縮約を繰り返す。
