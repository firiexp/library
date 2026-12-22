---
title: 木の直径(Tree Diameter)
documentation_of: //tree/structure/diameter.cpp
---

## 説明
木の直径長と、その両端点や経路の頂点列を求める。重みなし木では辺数を、重み付き木では辺の重みの和を距離とする。

## できること
頂点数を $N$、距離の型を `D` とする。辺重みは非負。最長経路が複数あればそのうち1本を選ぶ。

- `D diameter(g)`
  直径長を返す。空の木では `0` を返す。$O(N)$
- `pair<D, pair<int, int>> tree_diameter(g)`
  直径長と両端点を返す。空の木では `{0, {-1, -1}}` を返す。$O(N)$
- `pair<D, vector<int>> tree_diameter_path(g)`
  直径長と、一方の端点からもう一方まで順に並べた頂点列を返す。空の木では `{0, {}}` を返す。$O(N)$

## 使い方
無向辺を両方向に登録した隣接リスト `g` を渡す。重みなし木は `vector<vector<int>>`、重み付き木は `vector<vector<pair<int, T>>>`（`{隣接頂点, 重み}`）を使う。
`T` はコピー構築と代入ができ、`T()` が距離 0 を表す型とする。`<` で距離を比較でき、`+` で求めた経路上の重みの和が `T` に収まるようにする。

```cpp
vector<vector<int>> g = { {1}, {0, 2}, {1} };
auto [length, path] = tree_diameter_path(g);  // length = 2, path = {0, 1, 2}
```

## 実装上の補足
反復 DFS で任意の頂点から最遠点を求め、そこからもう一度探索する。葉ではその場で距離を比較し、分岐のない区間はスタックに積まずにたどる。
