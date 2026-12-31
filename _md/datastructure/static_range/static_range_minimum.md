---
title: 静的区間最小値(Static RMQ)
documentation_of: //datastructure/static_range/static_range_minimum.cpp
---

## 説明
更新のない配列に対して、任意の非空区間の最小値を求める。

## できること
配列の長さを $N$ とする。$N$ は `int` に収まり、要素型 `T` はデフォルト構築、コピー、`<` による比較ができること。

- `StaticRangeMinimum<T> rmq`
  空の配列で初期化する。$O(1)$
- `StaticRangeMinimum<T> rmq(a)`
  配列 `vector<T> a` から構築する。時間・領域ともに $O(N)$
- `void build(vector<T> a)`
  配列 `a` で再構築する。時間・領域ともに $O(N)$
- `T operator[](int i) const`
  元の配列の要素 `a[i]` を返す。$O(1)$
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
長さ $8$ 以下の短い区間は直接最小値を求め、中間の区間は小ブロックの最小値と 1 語のビットマスクで処理する。
長い区間は両端の窓の最小値と、ブロックごとの Disjoint Sparse Table を組み合わせて $O(1)$ で答える。
