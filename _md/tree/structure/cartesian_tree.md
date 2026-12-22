---
title: Cartesian Tree
documentation_of: //tree/structure/cartesian_tree.cpp
---

## 説明
配列から最小 Cartesian tree を構築する。各区間で最小値をとる最も左の添字を根にする。
中順走査で頂点をたどると、元の配列の添字順になる。

## できること
配列の長さを $N$ とする。要素型 `T` の `<` は狭義弱順序を定めるものとする。

- `cartesian_tree<children = true>(a)`
  `vector<T>` 型の配列 `a` から最小 Cartesian tree を構築し、`CartesianTree` を返す。$O(N)$
- `CartesianTree::root`
  根の添字（`int`）。空配列なら `-1`。
- `CartesianTree::parent`
  各頂点の親の添字を格納する長さ $N$ の `vector<int>`。根の親は `-1`。
- `CartesianTree::left`、`CartesianTree::right`
  各頂点の左の子と右の子の添字を格納する長さ $N$ の `vector<int>`。子がなければ `-1`。`children = false` ならどちらも空になる。

## 使い方
左右の子も使うときは `cartesian_tree(a)`、根と親だけでよいときは `cartesian_tree<false>(a)` を呼ぶ。

```cpp
vector<int> a = {3, 1, 4, 1, 5};
auto tree = cartesian_tree(a);
int root = tree.root;          // 1
int left = tree.left[root];    // 0
int right = tree.right[root];  // 3
int parent = tree.parent[2];   // 3
```

## 実装上の補足
頂点 `i` の挿入位置は `i - 1` から親をたどって探す。要素型を明示するときは `cartesian_tree<true, T>(a)` のように第 2 テンプレート引数に指定する。
