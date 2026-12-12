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
重心分解を用い、各子部分木の深さ頻度表を短い順に畳み込んで距離ごとの頂点対数を数える。
短い頻度表は直接計算し、長い場合は NTT を使う。
