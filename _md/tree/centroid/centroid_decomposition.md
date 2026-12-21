---
title: 重心分解(Centroid Decomposition)
documentation_of: //tree/centroid/centroid_decomposition.cpp
---

## 説明
木を重心で再帰的に分割し、重心木の根と各頂点の親・子を求める。
重心祖先までの距離も使う場合は `CentroidDecompositionQueryHelper` を使う。

## できること
頂点数を $N$ とする。

- `CentroidDecomposition cd(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  頂点 `u` と `v` を無向辺で結ぶ。償却 $O(1)$
- `int build(int start = 0)`
  `start` を含む木を重心分解し、重心木の根を返す。空の木なら `-1`。時間 $O(N\log N)$、領域 $O(N)$

## 使い方
`build` を呼ぶたびに、重心木の根 `root`、親配列 `parent`、子のリスト `children` を作り直す。
根と未到達頂点の親は `-1` となる。
分割中の成分に重心が2つあれば、元の木で `start` に近い方を選ぶ。

```cpp
CentroidDecomposition cd(3);
cd.add_edge(0, 1);
cd.add_edge(1, 2);
int root = cd.build();
```

この例では `root` は `1`、`parent` は `{1, -1, 1}`、`children[1]` は `{0, 2}` となる。

## 実装上の補足
反復 DFS で頂点を訪問順に並べ、各部分木を連続区間で表す。
頂点数が成分全体の半分を超える部分木は、列の中央にある頂点を含む。
中央の頂点から親をたどり、部分木の大きさが初めて半分を超える頂点を重心とする。

重心の子の部分木はそのまま分割できる。親側の成分を処理するときは、重心の部分木を列から除く。部分木の大きさを更新するのは重心の祖先だけでよい。
再帰の深さは重心木の高さ $O(\log N)$ に収まる。
