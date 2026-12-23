---
title: セグメント木の区間分解
documentation_of: //datastructure/internal/segment_range.cpp
---

## 説明
`SegmentTree`、`LazySegmentTree`、`DualSegmentTree` が使う内部部品。`DynamicLazySegmentTree` も配列へ移し替えるときに木のサイズを求める。
区間積と区間更新に使う部分木を列挙する。
`SegmentTree` と `LazySegmentTree` は左右の境界探索に `boundary` を使う。

## 実装上の補足
区間を左右に分け、それぞれの長さのビット列から部分木を選ぶ。
`Range` には葉の添字で空でない半開区間を渡す。`fold` と `visit` は列挙を進めるので、同じ区間を再び処理するときは `Range` を作り直す。
