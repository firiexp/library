---
title: 無向グラフの全域最小カット(Stoer–Wagner法)
documentation_of: //flow/min_cut/stoer_wagner.cpp
---

## 説明
非負重み付き無向グラフの全域最小カットを Stoer–Wagner 法で求める。

## できること
隣接行列 `graph` の行数を $V$ とする。`T` には零元 `T{}`、加算と大小・等値の比較が使える型を指定する。各カットの重みの和が `T` に収まる必要がある。

- `pair<T, vector<int>> stoer_wagner(vector<vector<T>> graph)`
  全域最小カットの重みと、カットの一方に属する頂点番号列を返す。$V < 2$ なら `{0, {}}`。最悪時間 $O(V^3)$、行列を除く作業領域 $O(V)$

## 使い方
$V \times V$ の対称な隣接行列を渡す。辺がない組は `0`、多重辺は重みの和を入れ、対角成分は使わない。

```cpp
vector<vector<long long>> graph{
    {0, 10, 0, 0},
    {10, 0, 3, 0},
    {0, 3, 0, 10},
    {0, 0, 10, 0}
};
auto [weight, side] = stoer_wagner(graph);  // weight == 3
```

## 実装上の補足
最大隣接順序で隣り合う頂点対ごとに最小カット値の下界を求め、縮約できる頂点対をまとめて処理する。
最小カットが複数ある場合はそのうちの1つを返す。
