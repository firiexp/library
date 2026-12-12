---
title: 静的区間mex
documentation_of: //datastructure/range_statistics/static_range_mex.cpp
---

## 説明
静的な整数配列に対する複数の区間 mex をまとめて求める。mex は区間に現れない最小の非負整数を指す。

## できること
配列長を $N$、クエリ数を $Q$ とする。

- `vector<int> static_range_mex(a, queries)` : 各半開区間 `[l, r)` の mex を `queries` と同じ順序で返す。空区間の mex は `0`。時間 $O((N+Q)\log N)$、追加領域 $O(N+Q)$。

## 使い方
`a` は `int` や `long long` などの符号付き整数の `vector`、`queries` は `vector<pair<int, int>>` とする。
座標圧縮は不要。負値や $N$ を超える値があっても答えに影響しないので、そのまま渡せる。

## 例
```cpp
vector<long long> a{0, 2, 1, -5, 1000000000000LL};
vector<pair<int, int>> queries{ {0, 3}, {1, 3}, {2, 2}};
auto answer = static_range_mex(a, queries);  // {3, 0, 0}
```

## 実装上の補足
クエリを右端の昇順に処理する。右端順に並んでいない場合、$Q < \lfloor N / 8 \rfloor$ ならクエリ番号をソートし、それ以外では右端ごとにまとめる。
値 $0,\ldots,N$ の最終出現位置を $-1$ で初期化し、右端未満の要素を順に反映する。セグメント木で最終出現位置が左端より小さい最初の値を探す。
