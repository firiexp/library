---
title: 辺除去後の連結判定
documentation_of: //graph/connectivity/edge_failure_connectivity.cpp
---

## 説明
静的な無向グラフで、指定した辺1本を除いた後の2頂点の連結性と、指定頂点から到達できる頂点数を調べる。
頂点番号と入力順の辺IDで指定でき、平行辺・自己ループ・非連結グラフも扱う。

## できること
頂点数を $V$、辺数を $E$ とする。$2E$ が `int` に収まる必要がある。

- `EdgeFailureConnectivity g(n)`
  `n` 頂点のグラフを作る。$O(V)$
- `EdgeFailureConnectivity g(const vector<vector<int>>& adj)`
  隣接リストから構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。辺番号は[隣接リストの走査順](../../guides/connectivity.html)に 0 から付ける。$O(V+E)$
- `int add_edge(u, v)`
  無向辺を追加し、0 から始まる追加順の辺 ID を返す。自己ループにも ID を割り当てる。償却 $O(1)$
- `void build()`
  全連結成分を前処理する。時間・領域ともに $O(V+E)$
- `bool connected_without_edge(u, v, edge_id) const`
  指定した辺を除いたとき、`u` と `v` が連結なら `true` を返す。$O(1)$
- `int component_size_without_edge(u, edge_id) const`
  指定した辺を除いたとき、`u` から到達できる頂点数を `u` 自身も含めて返す。$O(1)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた頂点 `u` と `v` の間の辺が橋なら `true` を返す。$O(1)$

## 使い方
入力順の辺 ID が必要なら `add_edge` の返り値を使う。辺の追加後は `build()` を呼ぶ。

```cpp
EdgeFailureConnectivity g(3);
int e = g.add_edge(0, 1);
g.add_edge(1, 2);
g.build();
bool connected = g.connected_without_edge(0, 2, e);
int size = g.component_size_without_edge(2, e);
```

辺 `e` を除くと、頂点2と同じ連結成分には頂点1と2が残る。`connected` は `false`、`size` は2となる。

`u == v` のときは常に `true`。元から別の連結成分なら `false`。
別成分の辺や自己ループを除いても結果は変わらず、平行辺は指定した1本だけを除く。

## 実装上の補足
LowLink の探索で、各頂点が属する連結成分と DFS 木の部分木サイズを求める。
橋を 1 本取り除くと、橋を含む連結成分は子側の部分木と残りの頂点に分かれる。DFS の訪問順から各頂点がどちらに属するかを判定する。
