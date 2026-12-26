---
title: 4 分ヒープ
documentation_of: //datastructure/internal/quaternary_heap.cpp
---

## 説明
`BinaryHeap` が優先度の高い要素を取り出すために使う。`heap_detail::QuaternaryHeap<T, Compare>` は各要素に最大 4 個の子を持つヒープを配列で表す。

## 実装上の補足
ヒープの大きさと要素の型に応じて、根から順に比較する方法と、葉まで子を繰り上げてから要素を持ち上げる方法を使い分ける。
`replace_top(x)` は空でないヒープの根を `x` に置き換える。`values()` が返す配列の要素は優先度順に並ぶとは限らない。
