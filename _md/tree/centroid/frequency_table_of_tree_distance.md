---
title: Frequency Table of Tree Distance
documentation_of: //tree/centroid/frequency_table_of_tree_distance.cpp
---

## 説明
木上の距離ごとの頂点対数を求める。
頂点対は順序を区別せず、異なる 2 頂点だけを数える。

## できること
頂点数を $N$ とする。返り値は長さ $N$ の配列で、添字 $d$ の要素は距離 $d$ の頂点対の個数を表す。

- `vector<long long> frequency_table_of_tree_distance(const vector<vector<int>> &g)`
  隣接リスト `g` から距離ごとに頂点対を数える。$O(N\log^2 N)$
- `vector<long long> frequency_table_of_tree_distance(int n, const vector<pair<int, int>> &edges)`
  頂点数 `n` と辺の配列 `edges` から距離ごとに頂点対を数える。次数 $3$ 以上の頂点が高々 $1$ 個なら $O(N)$、それ以外は $O(N\log^2 N)$

## 使い方
頂点番号は 0-indexed とする。隣接リストには各辺を両方向に、辺の配列には各辺を 1 回ずつ入れる。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
auto count = frequency_table_of_tree_distance(4, edges);  // {0, 3, 3, 0}
```

## 実装上の補足
浅い木では葉から順に距離の分布をまとめ、深い木では重心分解と NTT を使う。
辺の配列を渡すと、分岐点が高々 1 つの木では枝の長さから直接数える。
