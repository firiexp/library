---
title: 静的区間で各値が最初に現れる添字の列挙
documentation_of: //datastructure/range_statistics/static_range_distinct_report.cpp
---

## 説明
静的配列の区間 $[l, r)$ に含まれる各値について、区間内で最初に現れる添字を列挙する。

## できること
配列の長さを $N$、区間内の値の種類数を $K$ とする。

- `StaticRangeDistinctReport<Value> q(const vector<Value>& values)`
  配列から構築する。時間・領域 $O(N \log N)$
- `void enumerate(int l, int r, F&& visit) const`
  半開区間 $[l, r)$ に含まれる各値について、区間内で最初に現れる元の配列上の添字 `i` を `visit(i)` に渡す（順不同）。`visit` の処理を除き $O(K)$

## 使い方
`Value` は `<` で比較できる型とする。
区間長ではなく種類数 $K$ に比例する時間で列挙できるため、重複が多い区間から各値の初回出現だけを処理したいときに使える。種類数だけが必要なら `StaticRangeDistinct` を使う。

```cpp
vector<int> key = {2, 1, 2, 1, 3};
vector<int> val = {700, 300, 200, 800, 400};
StaticRangeDistinctReport<int> q(key);

long long total = 0;
q.enumerate(1, 5, [&](int i) { total += val[i]; }); // 添字 1, 2, 4 が渡され 900
```

## 実装上の補足
各位置について同じ値が直前に現れた位置を Sparse Table に載せ、区間最小値が $l$ 未満である限りその位置で区間を分割しながら列挙する。
