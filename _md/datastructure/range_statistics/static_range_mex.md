---
title: 静的区間mex
documentation_of: //datastructure/range_statistics/static_range_mex.cpp
---

## 説明
静的な整数配列に対する複数の区間 mex をまとめて求める。mex は区間に現れない最小の非負整数を指す。

## できること
配列長を $N$、クエリ数を $Q$ とする。

- `vector<int> static_range_mex(a, queries)` : 各半開区間 `[l, r)` の mex を `queries` と同じ順序で返す。空区間の mex は `0`。全クエリの左端が同じなら時間 $O(N+Q)$、一般には時間 $O((N+Q)\log N)$。追加領域 $O(N+Q)$。

## 使い方
`a` は `int` や `long long` などの整数の `vector`、`queries` は `vector<pair<int, int>>` とする。
座標圧縮は不要。負値や $N$ を超える値があっても答えに影響しないので、そのまま渡せる。

## 例
```cpp
vector<long long> a{0, 2, 1, -5, 1000000000000LL};
vector<pair<int, int>> queries{ {0, 3}, {1, 3}, {2, 2}};
auto answer = static_range_mex(a, queries);
```

この例では `answer` は `{3, 0, 0}` になる。

## 実装上の補足
クエリを右端の昇順に処理し、左端が共通なら出現した値をビット列に記録する。
一般には全クエリを含む区間の mex と、最長のクエリ区間の長さの小さい方を答えの上限とする。
上限未満の値ごとに、最終出現位置をセグメント木に記録する。
