---
title: 静的区間最小値(Static RMQ)
documentation_of: //datastructure/static_range/static_range_minimum.cpp
---

## 説明
更新のない配列に対して、任意の非空区間の最小値を求める。

## できること
配列の長さを $N$ とする。$N$ は `int` に収まり、要素型 `T` はデフォルト構築、コピー、`<` による比較ができること。これらの操作を $O(1)$ とする。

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
`unsigned` のビット数を $W$ とする。長さ $9$ と $4W+1$ の区間について、開始位置ごとに最小値を前計算する。
クエリでは両端から同じ長さの区間を取り、残りを覆うブロックの最小値と合わせる。

長さ $8$ 以下の区間で要素が整数なら、左右から半分ずつ取る。長さが奇数のときは中央を両方に含める。左右それぞれで両端とその間の値を合わせ、長さで分岐せずに最小値を求める。他の型では区間を直接走査する。

小ブロックは長さ $9$ で、$8$ 要素おきに置く。直近 $W$ 個のブロックから最小値の候補を単調スタックに残し、候補の位置を 1 語のビット列で表す。
大ブロックは長さ $4W+1$ で、$4W$ 要素おきに置く。各ブロックの最小値から Disjoint Sparse Table の各行を作る。
$\log N \le W$ なので、表の構築時間と領域は $O((N/W)\log N) = O(N)$ である。
