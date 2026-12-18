---
title: 双対セグメント木（区間作用と点取得）
documentation_of: //datastructure/segmenttree/dualsegtree.cpp
---

## 説明
区間に作用を適用し、各点での作用の合成結果を取得する。区間の集約値は保持しない。
作用の合成は結合則を満たすものを使う。

## できること
配列長を $N$、`M` の各演算を $O(1)$ とする。

- `DualSegmentTree<M> seg(n)`
  長さ `n`、初期値がすべて `M::e()` の双対セグメント木を作る。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void apply(int l, int r, T x)`
  半開区間 `[l, r)` に作用 `x` を適用する。$O(\log N)$
- `void set(int k, const T &x)`
  位置 `k` の作用を `x` に置き換える。$O(\log N)$
- `T get(int k)` / `seg[k]`
  位置 `k` にかかっている作用の合成結果を返す。$O(\log N)$

## 使い方
`M` に `using T`、`static T f(T, T)`、`static T e()` を定義して使う。
`f(a, b)` は「先に `a`、後に `b` を適用した合成」を返すようにする。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

DualSegmentTree<Monoid> seg(4);
seg.apply(0, 3, 5);
seg.set(1, 2);
long long a = seg.get(1);  // 2
long long b = seg.get(2);  // 5
```

初期配列 `a` が別にあるときは、`seg.get(p)` で得た作用を `a[p]` に適用して答えを作る。

## 実装上の補足
区間更新では境界をまたぐ祖先だけを伝播し、区間内に収まる部分木の作用を保つ。
`eval` で単位元判定をするため、`T` には `==` が必要である。
