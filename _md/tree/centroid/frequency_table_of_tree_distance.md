---
title: Frequency Table of Tree Distance
documentation_of: //tree/centroid/frequency_table_of_tree_distance.cpp
---

## 説明
木上の距離ごとの頂点対数を求める。
頂点対は順序を区別せず、異なる 2 頂点だけを数える。

## できること
頂点数を $N$ とする。

- `vector<long long> frequency_table_of_tree_distance(const vector<vector<int>> &g)`
  隣接リスト `g` から距離 $d$ の頂点対数を `res[d]`（`res[0] = 0`）に入れた長さ $N$ の配列 `res` を計算する。　$O(N\log^2 N)$
- `vector<long long> frequency_table_of_tree_distance(int n, const vector<pair<int, int>> &edges)`
  頂点数 `n` と辺の配列 `edges` から距離 $d$ の頂点対数を `res[d]`（`res[0] = 0`）に入れた長さ $N$ の配列を計算する。 $O(N\log^2 N)$

## 使い方
頂点番号は 0-indexed とする。隣接リストには各辺を両方向に、辺の配列には各辺を 1 回ずつ入れる。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
auto count = frequency_table_of_tree_distance(4, edges);  // {0, 3, 3, 0}
```

## 実装上の補足
重心分解を用い、各子部分木の深さの度数分布を NTT で畳み込む。
