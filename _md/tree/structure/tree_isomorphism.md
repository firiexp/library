---
title: 木の同型判定と頂点対応
documentation_of: //tree/structure/tree_isomorphism.cpp
---

## 説明
2本の木が同型かを判定し、同型なら頂点の対応を返す。
2本の木に共通の同型類を使い、部分木の構造を厳密に比較する。

## できること
2本の木の頂点数の大きい方を $N$ とする。

- `TreeIsomorphismResult tree_isomorphism(g, h)`
  根を指定せずに同型性を判定する。時間 $O(N)$、追加領域 $O(N)$
- `TreeIsomorphismResult rooted_tree_isomorphism(g, h, root_g, root_h)`
  指定した根同士を対応させる同型写像を求める。時間 $O(N)$、追加領域 $O(N)$
- `result.exists`
  同型なら `true`、非同型なら `false`。
- `result.mapping[v]`
  1本目の頂点 `v` に対応する2本目の頂点番号。非同型なら `mapping` は空。

## 使い方
単純な無向木の隣接リストを `vector<vector<int>>` で渡す。
2本とも空なら根の指定は使わず、`exists` は `true`、`mapping` は空になる。

```cpp
auto result = tree_isomorphism(g, h);
if (result.exists) {
    int matched_vertex = result.mapping[v];
}
```

対応は全単射で、すべての辺を保つ。複数の対応がある場合はそのうち1つを返し、辞書順最小性は保証しない。
頂点・辺のラベルは扱わない。

## 実装上の補足
2本の木の部分木を高さが低い順に分類し、同じ同型類の子同士を対応させる。
根なし版は `tree_center` で中心を求める。中心が2個なら、その間の辺を除いて両側の部分木を比較し、中心の対応を決める。
