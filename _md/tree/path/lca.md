---
title: 最近共通祖先(LCA)
documentation_of: //tree/path/lca.cpp
---

## 説明
重みなし木の2頂点の最近共通祖先と距離を求める。

## できること
頂点数を $N$ とする。Euler Tour の頂点列の長さ $2N-1$ が `int` に収まる必要がある。

- `LCA tree(n)`
  頂点数 `n` で初期化する。`add_edge` で辺を追加してから `build` を呼ぶ。$O(N)$
- `LCA tree(graph, root = 0)`
  木の隣接リストから頂点 `root` を根として構築する。時間・領域 $O(N)$
- `void add_edge(int u, int v)`
  最初の `build` または `eulertour` の前に無向辺を追加する。償却 $O(1)$
- `void eulertour(int root = 0)`
  頂点 `root` を根として Euler Tour の頂点列 `vs`、各頂点の深さ `depth`、初出位置 `id` を求める。$O(N)$
- `void build(int root = 0)`
  頂点 `root` を根として前処理する。根を変えて呼び直せる。時間・領域 $O(N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(1)$
- `int dist(int u, int v) const`
  `u` と `v` の距離 (経路に存在する辺の個数) を返す。$O(1)$

## 使い方
隣接リストを参照する場合は呼び出し側で保持する。従来の公開メンバ `G` は廃止した。
`eulertour` を単独で呼んだ後は、`lca` や `dist` を使う前に `build` を呼ぶ。

```cpp
vector<vector<int>> graph = { {1}, {0, 2, 3}, {1}, {1} };
LCA tree(graph);
int w = tree.lca(2, 3);  // 1
int d = tree.dist(2, 3); // 2
```

木のパスクエリ・動的木との使い分けは[木のパス・LCA・UnionFind の選び方](../../guides/tree_and_unionfind_guide.html)を参照。

## 実装上の補足
隣接先を CSR に格納し、DFS で親の初出位置を行きがけ順に並べる。
最近共通祖先の検索には `StaticRangeMinimum<int>` を使う。
