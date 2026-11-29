---
title: Frequency Table of Tree Distance
documentation_of: //tree/centroid/frequency_table_of_tree_distance.cpp
---

## 説明
木上の距離ごとの頂点対数を求める。
頂点対は順序を区別せず、異なる2頂点だけを数える。

## できること
頂点数を $N$ とする。

- `vector<long long> frequency_table_of_tree_distance(const vector<vector<int>>& g)`
  長さ $N$ の距離頻度表を返す。`res[0] = 0`、`res[d]` は距離 `d` の頂点対数。$O(N\log^2 N)$

## 使い方
隣接リストを渡して呼ぶ。

## 実装上の補足
- 重心分解を使い、重心を端点とする対をもう一方の頂点までの距離ごとに数える。
- 異なる子部分木にまたがる対は、すべての子部分木を合わせた深さ頻度の二乗畳み込みから、各子部分木の二乗畳み込みを引いて数える。
- 短い深さ頻度表の二乗は直接計算し、長い場合は係数の上界と変換長に応じて NTT に使う素数の個数を選ぶ。
