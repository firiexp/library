---
title: 重心分解(Centroid Decomposition)
documentation_of: //tree/centroid/centroid_decomposition.cpp
---

## 説明
木を重心で再帰的に分割し、重心木の根と各頂点の親・子を求める。
重心祖先までの距離も使う場合は `CentroidDecompositionQueryHelper` を使う。

## できること
頂点数を $N$ とする。辺数の 2 倍は `int` に収まるものとする。

- `CentroidDecomposition cd(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  頂点 `u` と `v` を無向辺で結ぶ。償却 $O(1)$
- `int build(int start = 0)`
  `start` を含む木を重心分解し、重心木の根を返す。空の木なら `-1`。時間 $O(N\log N)$、領域 $O(N)$

## 使い方
辺を追加したら `build` を呼ぶ。構築後は `G[v]` で元の木の隣接頂点、`children[v]` で重心木の子を列挙できる。
どちらも読み取り専用で、再構築した後は各行を取り直す。

`build` のたびに重心木の根 `root`、親配列 `parent`、子のリスト `children` を作り直す。
根と未到達頂点の親は `-1` となる。
分割中の成分に重心が 2 つあれば、元の木で `start` に近い方を選ぶ。

```cpp
CentroidDecomposition cd(3);
cd.add_edge(0, 1);
cd.add_edge(1, 2);
int root = cd.build();  // root == 1, cd.parent == vector<int>({1, -1, 1})
```

`children[1]` を走査すると、頂点 `1` の子である `0` と `2` を取り出せる。

## 実装上の補足
元の木と重心木の隣接リストは CSR 形式で保持する。
反復 DFS で頂点を訪問順の連続区間に並べて重心を求め、再帰の深さを重心木の高さ $O(\log N)$ に収める。
