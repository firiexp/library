---
title: 静的区間最小値(Static RMQ)
documentation_of: //datastructure/static_range/static_range_minimum.cpp
---

## 説明
更新のない配列に対して、任意の非空区間の最小値を求める。

## できること
配列の長さを $N$ とする。要素型 `T` は `<` で比較できるものとする。

- `StaticRangeMinimum<T> rmq(a)`
  配列 `vector<T> a` から構築する。時間・領域ともに $O(N \log N)$
- `T query(int l, int r) const`
  半開区間 $[l, r)$（$0 \le l < r \le N$）の最小値を返す。$O(1)$

## 使い方
```cpp
vector<int> a = {7, 3, 6, 1, 5};
StaticRangeMinimum<int> rmq(a);
int x = rmq.query(0, 3);  // 3
int y = rmq.query(2, 5);  // 1
```

## 実装上の補足
配列が大きいときは固定長ブロックに分割し、ブロック間のみ Sparse Table を構築して時間・メモリの定数倍を抑える。
ブロックをまたぐクエリは両端の累積最小値とブロック間の Sparse Table から求め、同一ブロック内に収まるクエリは直接走査する。
