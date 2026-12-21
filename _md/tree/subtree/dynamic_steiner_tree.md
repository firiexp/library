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
  `selected` が `true` なら頂点 `v` を選択し、`false` なら解除する。状態が変われば $O(\log_{64} N)$、変わらなければ $O(1)$
- `int edge_count() const`
  選択頂点を結ぶ最小部分木の辺数を返す。$O(1)$

## 使い方
```cpp
vector<vector<int>> graph{ {1}, {0, 2, 3}, {1}, {1} };
DynamicSteinerTree tree(graph);
tree.set_active(0, true);
tree.set_active(2, true);
tree.set_active(3, true);
int before = tree.edge_count();
tree.set_active(2, false);
int after = tree.edge_count();
```

`before` は 3、`after` は 2 になる。

## 実装上の補足
選択した頂点を DFS の行きがけ順に `FastSet` で管理する。
行きがけ順の両端や更新位置の前後にある頂点を使い、`LCA` で求めた最近共通祖先の深さから辺数を更新する。
`unsigned long long` が64ビットの環境で使える。
