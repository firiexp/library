---
title: 木の同型判定と頂点対応
documentation_of: //tree/structure/tree_isomorphism.cpp
---

## 説明
2本の木が同型かを判定し、同型なら頂点の対応を返す。

## できること
頂点数を $N$ とする。

- `TreeIsomorphismResult tree_isomorphism(g, h)`
  根を指定せずに同型性を判定する。$O(N)$
- `TreeIsomorphismResult rooted_tree_isomorphism(g, h, root_g, root_h)`
  指定した根同士を対応させる同型写像を求める。$O(N)$
- `result.exists`
  同型なら `true`、非同型なら `false`。
- `result.mapping[v]`
  1本目の頂点 `v` に対応する2本目の頂点番号。非同型なら `mapping` は空。

## 使い方
無向木の隣接リストを `vector<vector<int>>` で渡す。対応が複数ある場合はそのうち1つを返す。

```cpp
auto result = tree_isomorphism(g, h);
if (result.exists) {
    int to = result.mapping[v];
}
```

## 実装上の補足
2本の木の部分木をまとめて分類し、形が同じ部分木の根同士を対応させる。
根なし版は `tree_center` で中心を求める。中心が2個なら、その間の辺を除いて両側の部分木を比較し、中心の対応を決める。
