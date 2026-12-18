---
title: 動的セグメント木
documentation_of: //datastructure/segmenttree/dynamic_segtree.cpp
---

## 説明
必要なノードだけ作る動的セグメント木。
大きい座標範囲に対する 1 点更新、区間積、左右の境界探索を扱う。

## できること
配列長を $N$、モノイド演算と述語の判定を $O(1)$ とする。

- `DynamicSegmentTree<M> seg(n)`
  長さ `n`、初期値がすべて `M::e()` の動的セグメント木を作る。$O(1)$
- `long long size() const`
  配列の長さを返す。$O(1)$
- `void reserve(size_t sz)`
  ノード配列を `sz` 個ぶん予約する。生成済みノード数に比例する時間
- `void set(long long k, T x)`
  位置 `k` を `x` に置き換える。償却 $O(\log N)$
- `void add(long long k, T x)`
  位置 `k` を `M::f(old, x)` で更新する。償却 $O(\log N)$
- `T query(long long l, long long r)`
  半開区間 `[l, r)` の積を返す。空区間なら `M::e()`。$O(\log N)$
- `T all_query() const`
  配列全体の積を返す。$O(1)$
- `T get(long long k)`
  位置 `k` の値を返す。$O(\log N)$
- `T operator[](long long k)`
  `get(k)` の短縮形。$O(\log N)$
- `long long search_right(long long l, F cond) const`
  `cond(query(l, r))` を満たす最大の `r` を返す。末尾まで成立すれば `n`。$O(\log N)$
- `long long search_left(long long r, F cond) const`
  `cond(query(l, r))` を満たす最小の `l` を返す。先頭まで成立すれば `0`。$O(\log N)$

## 使い方
`M` に `using T`、`static T f(T, T)`、`static T e()` を定義して使う。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

DynamicSegmentTree<Monoid> seg((long long)1e9);
seg.add(123456789, 5);
seg.set(987654321, 7);
long long ans = seg.query(100000000, 900000000);
```

## 実装上の補足
未生成ノードは単位元として扱う。
`get` と `operator[]` は有効な位置 `0 <= k < n` の葉へ直接降下し、未生成なら単位元を返す。作業領域は $O(1)$。
境界探索は `0 <= l, r <= n`、`cond(M::e()) == true`、区間を伸ばす方向に判定が単調であることを前提とする。
集約順序を保つので非可換モノイドにも対応する。
大量の更新を先に見積もれるときは `reserve()` で再確保を減らせる。
この実装は初期配列をまとめて与える構築は持たず、必要な位置だけ更新して使う。
