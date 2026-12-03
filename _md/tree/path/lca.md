---
title: 最近共通祖先(LCA)
documentation_of: //tree/path/lca.cpp
---

## 説明
重みなし木の2頂点の最近共通祖先と距離を求める。

## できること
頂点数を $N$ とする。

- `LCA lca(n)`
  頂点数 `n` で初期化する。`add_edge` で辺を追加してから `build` を呼ぶ。$O(N)$
- `LCA lca(graph, root = 0)`
  木の隣接リストから、頂点 `root` を根としてクエリの表を構築する。$O(N\log N)$
- `void add_edge(int u, int v)`
  木辺を張る。償却 $O(1)$
- `void eulertour(int root = 0)`
  頂点 `root` を根として Euler Tour の頂点列 `vs`、各頂点の深さ `depth` と初出位置 `id` を求める。$O(N)$
- `void build(int root = 0)`
  頂点 `root` を根として Euler Tour とクエリの表を構築する。根を変えて呼び直せる。$O(N\log N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(1)$
- `int dist(int u, int v) const`
  `u` と `v` を結ぶ経路の辺数を返す。$O(1)$

## 使い方
```cpp
vector<vector<int>> graph = { {1}, {0, 2, 3}, {1}, {1} };
const LCA tree(graph);
int w = tree.lca(2, 3);
int d = tree.dist(2, 3);
```

この例では `w` は頂点 `1`、距離 `d` は `2` となる。
空の木でも構築できる。クエリには木にある頂点を指定する。

`depth[v]` は頂点 `v` の深さを表す。従来のツアー位置 `i` での深さは `depth[vs[i]]` で得られる。
`buildLCA(root)` は `build(root)` に置き換える。クエリで使う根を変えるときも `build(root)` を呼ぶ。

## 実装上の補足
根を除く頂点を DFS の行きがけ順に並べ、各頂点の親の初出位置を Sparse Table に格納する。
