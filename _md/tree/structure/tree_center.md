---
title: 木の中心(Tree Center)
documentation_of: //tree/structure/tree_center.cpp
---

## 説明
重みなしの無向木で、他の頂点までの距離の最大値が最も小さくなる頂点を求める。
この頂点を中心、距離の最大値を半径と呼ぶ。

## できること
頂点数を $N$ とする。

- `pair<int, vector<int>> tree_center(const vector<vector<int>>& g)`
  半径と中心の一覧を返す。空の木には `{0, {}}` を返す。時間 $O(N)$、追加領域 $O(N)$

## 使い方
無向木の隣接リストを渡す。中心は 1 個または隣り合う 2 個で、2 個なら頂点 $0$ から遠い順に並ぶ。

```cpp
vector<vector<int>> g{ {1}, {0, 2}, {1, 3}, {2} };
auto [radius, centers] = tree_center(g);  // 2, {2, 1}
```

## 実装上の補足
葉を外側から一層ずつ取り除き、最後に残る頂点を求める。
葉になった頂点では次数を記録していた場所に次の葉の番号を入れる。
