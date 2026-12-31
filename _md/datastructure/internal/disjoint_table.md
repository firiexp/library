---
title: Disjoint Sparse Table の行の構築
documentation_of: //datastructure/internal/disjoint_table.cpp
---

## 説明
`DisjointSparseTable` と `StaticRangeMinimum` が使う内部部品。各区間を中央で分け、左半分では各位置から中央までの積を、右半分では中央から各位置までの積を求める。

## 実装上の補足
`static_range_detail::build_rows(table, base, lg, merge)` は `table[base]` を元の配列とし、その後ろの `lg - 1` 行を埋める。呼び出す前に必要な行数を確保しておく。

`static_range_detail::top_bit(x)` は正の `unsigned` 整数 `x` について、最上位ビットの位置を返す。最下位ビットを $0$ と数える。
