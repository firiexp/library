---
title: 部分木の区間クエリ変換
documentation_of: //tree/subtree/subtree_ranges.cpp
---

## 説明
根付き木の各部分木を連続区間に変換する。

## できること
頂点数を $N$、頂点番号を $0$ から $N-1$ とする。
返り値の `ranges[v]` は、頂点 $v$ の部分木が占める半開区間 $[l_v, r_v)$ で、頂点 $v$ 自身の位置は $l_v$。

- `vector<pair<int, int>> subtree_ranges(const vector<int>& parent)`
  親配列 `parent`（`parent[0] = -1`、$v \ge 1$ で $0 \le \mathrm{parent}[v] < v$）から、隣接リストや DFS を使わずに区間を求める。各頂点の子は頂点番号の昇順に並ぶ。$O(N)$
- `vector<pair<int, int>> subtree_ranges(int n, const vector<pair<int, int>>& edges, int root = 0)`
  頂点数 `n` と木の無向辺の列 `edges` から、`root` を根として区間を求める。辺は順不同で、各辺の端点はどちらを先に書いてもよい。各頂点の子は親との辺が `edges` に現れる順に並ぶ。$O(N)$

## 使い方
頂点 $v$ の値を位置 `ranges[v].first` に置くと、部分木クエリを区間 `[l, r)` のクエリとして扱える。

```cpp
auto ranges = subtree_ranges({-1, 0, 0, 1, 1});
auto [l, r] = ranges[1]; // [1, 4) に頂点 1, 3, 4 が並ぶ
BIT<int> bit(5);
bit.add(ranges[3].first, 7);
bit.add(ranges[2].first, 2);
int sum = bit.sum(l, r); // 7
```

```cpp
vector<pair<int, int>> edges = { {1, 3}, {4, 2}, {0, 3}, {3, 4} };
auto intervals = subtree_ranges(5, edges, 4);
auto [left, right] = intervals[3]; // [2, 5) に頂点 3, 1, 0 が並ぶ
```
