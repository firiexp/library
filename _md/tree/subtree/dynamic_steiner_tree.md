---
title: 木の頂点部分集合を結ぶ最小部分木の辺の数
documentation_of: //tree/subtree/dynamic_steiner_tree.cpp
---

## 説明
重みなし木で頂点の選択・解除を行いながら、選択した全頂点を結ぶ最小部分木の辺数を求める。

## できること
頂点数を $N$ とする。

- `DynamicSteinerTree tree(graph)`
  木の隣接リスト `const vector<vector<int>>& graph` から構築する。初期状態は全頂点が未選択。$2N-1$ が `int` に収まる必要がある。時間・領域 $O(N)$
- `void set_active(int v, bool selected)`
  `selected` が `true` なら頂点 `v` を選択し、`false` なら解除する。$O(\log N)$
- `int edge_count() const`
  選択頂点を結ぶ最小部分木の辺数を返す。$O(1)$

## 使い方
```cpp
vector<vector<int>> graph{ {1}, {0, 2, 3}, {1}, {1} };
DynamicSteinerTree tree(graph);
tree.set_active(0, true);
tree.set_active(2, true);
tree.set_active(3, true);
int before = tree.edge_count(); // 3
tree.set_active(2, false);
int after = tree.edge_count();  // 2
```

## 実装上の補足
選択した頂点を DFS の行きがけ順に巡回し、隣り合う頂点間の距離を `LCA` で求める。
選択・解除のたびに、その頂点の前後だけを更新する。
