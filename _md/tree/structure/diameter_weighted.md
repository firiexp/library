---
title: 木の直径(重み付き)
documentation_of: //tree/structure/diameter_weighted.cpp
---

## 説明
辺の重みの和を距離として、重み付き木の直径を求める。

## できること
頂点数を $N$ とする。隣接リスト `g` は `vector<vector<pair<int, T>>>`（`{隣接頂点, 重み}` を両方向に登録、辺重みは非負）とする。

- `T diameter(g)`
  直径長を返す。空の木では `0` を返す。$O(N)$
- `pair<T, pair<int, int>> tree_diameter(g)` / `tree_diameter_weighted(g)`
  直径長と両端点を返す。空の木では `{0, {-1, -1}}` を返す。$O(N)$
- `pair<T, vector<int>> tree_diameter_path(g)` / `tree_diameter_weighted_path(g)`
  直径長と、一方の端点からもう一方まで順に並べた頂点列を返す。最長経路が複数あればそのうち1本を選ぶ。空の木では `{0, {}}` を返す。$O(N)$

## 使い方
`T` はコピー構築と代入ができ、`T()` が距離 0 を表す型とする。`<` で距離を比較でき、`+` で求めた経路上の重みの和が `T` に収まるようにする。

```cpp
vector<vector<pair<int, long long>>> g = {
    { {1, 4} },
    { {0, 4}, {2, 7} },
    { {1, 7} }
};
auto [length, ends] = tree_diameter(g);  // length = 11, ends = {2, 0}
```

## 実装上の補足
重みなし木と同じ反復 DFS で直径を求める。経路を返す場合だけ、2 回目の探索で親を記録する。
