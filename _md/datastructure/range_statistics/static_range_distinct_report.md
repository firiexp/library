---
title: 静的区間で各値が最初に現れる添字の列挙
documentation_of: //datastructure/range_statistics/static_range_distinct_report.cpp
---

## 説明
静的配列の区間 $[l, r)$ に含まれる各値について、区間内で最初に現れる添字を列挙する。

## できること
配列の長さを $N$、区間内の値の種類数を $K$ とする。$N$ は `int` に収まる必要がある。

- `StaticRangeDistinctReport<Value> q(const vector<Value>& values)`
  配列から構築する。時間 $O(N \log N)$、領域 $O(N)$
- `void enumerate(int l, int r, F&& visit) const`
  半開区間 $[l, r)$ で各値が最初に現れる添字 `i` を `visit(i)` に渡す（順不同）。`visit` の処理を除き $O(K)$（`visit` の呼び出しは $K$ 回）

## 使い方
`Value` は `<` で比較できる型とする。添字は $0$ 始まりで、$0 \le l \le r \le N$ とする。
種類数だけが必要なら `StaticRangeDistinct` を使う。

```cpp
vector<int> key = {2, 1, 2, 1, 3};
vector<int> val = {700, 300, 200, 800, 400};
StaticRangeDistinctReport<int> q(key);

long long total = 0;
q.enumerate(1, 5, [&](int i) { total += val[i]; });
```

この例では添字 `1`、`2`、`4` に対応する値を足し、`total` は 900 になる。

## 実装上の補足
`StaticRangeDistinct` と同じ手順で、各値が直前に現れた位置を求める。ブロックごとの最小値から `StaticRangeMinimum` を構築する。
列挙時は、直前の位置が $l$ 未満の要素を含むブロックを探す。
