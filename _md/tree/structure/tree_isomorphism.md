---
title: 木の同型判定と頂点対応
documentation_of: //tree/structure/tree_isomorphism.cpp
---

## 説明
2 本の無向木が同型かを判定し、同型なら頂点の対応を一つ返す。

## できること
頂点数を $N$ とする。頂点数が異なる木は同型でない。空の木同士は同型とする。

- `TreeIsomorphismResult tree_isomorphism(g, h)`
  根を指定せずに同型性を判定する。時間・追加領域は $O(N)$
- `TreeIsomorphismResult rooted_tree_isomorphism(g, h, root_g, root_h)`
  指定した根同士を対応させる同型写像を求める。時間・追加領域は $O(N)$
- `result.exists`
  同型なら `true`、非同型なら `false`
- `result.mapping[v]`
  `g` の頂点 `v` に対応する `h` の頂点番号。非同型なら `mapping` は空

## 使い方
各木の隣接リストを `vector<vector<int>>` で渡す。`mapping` を参照する前に `exists` を確認する。

```cpp
auto result = tree_isomorphism(g, h);
if (result.exists) {
    int to = result.mapping[v];
}
```

## 実装上の補足
根を指定しない場合は木の中心を使う。中心が 2 個なら、その間の辺を除いて両側の部分木を比較する。
2 本の木の部分木を葉から順に分類し、同じ形の子を対応させて写像を復元する。
