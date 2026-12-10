---
title: 最近共通祖先(LCA)
documentation_of: //tree/path/lca.cpp
---

## 説明
重みなし木の2頂点の最近共通祖先と距離を求める。

## できること
頂点数を $N$ とする。

- `LCA tree(n)`
  頂点数 `n` で初期化する。`add_edge` で辺を追加してから `build` を呼ぶ。$O(N)$
- `LCA tree(graph, root = 0)`
  木の隣接リストから頂点 `root` を根として構築する。時間・領域 $O(N\log N)$
- `void add_edge(int u, int v)`
  木辺を張る。償却 $O(1)$
- `void eulertour(int root = 0)`
  頂点 `root` を根として Euler Tour の頂点列 `vs`、各頂点の深さ `depth`、初出位置 `id` を求める。$O(N)$
- `void build(int root = 0)`
  頂点 `root` を根として前処理する。根を変えて呼び直せる。時間・領域 $O(N\log N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(1)$
- `int dist(int u, int v) const`
  `u` と `v` の距離 (経路に存在する辺の個数) を返す。$O(1)$

## 使い方
```cpp
vector<vector<int>> graph = { {1}, {0, 2, 3}, {1}, {1} };
LCA tree(graph);
int w = tree.lca(2, 3);  // 1
int d = tree.dist(2, 3); // 2
```

## 実装上の補足
根を除く頂点を DFS の行きがけ順に並べ、親の初出位置の最小値から最近共通祖先を求める。
64要素ごとのブロックに分け、ブロック内はビットマスク、ブロック間は Sparse Table を使うことで、前処理領域の定数倍を抑えている。
