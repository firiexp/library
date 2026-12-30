---
title: 同じ値の出現位置と間隔
documentation_of: //datastructure/internal/range_distinct.cpp
---

## 説明
`StaticRangeDistinct`、`offline_range_distinct`、`StaticRangeDistinctReport` が使う内部部品。各位置について、同じ値が直前に現れた位置を求める。

## 実装上の補足
`range_distinct_detail::previous(values, prev)` は、値の種類数を返す。初めて現れた値の位置には $-1$ を入れる。入力が狭義単調な場合は `prev` を作らずに配列長を返す。

`range_distinct_detail::gaps(prev)` は同じ値の出現間隔の最小値と最大値を返す。最大値を求めるときだけ、各値が配列の両端の一つ外にも現れるとみなす。
