---
title: 動的遅延セグメント木
documentation_of: //datastructure/segmenttree/dynamic_lazy_segtree.cpp
---

## 説明
座標をあらかじめ圧縮せずとも区間更新と区間集約をオンラインで処理する。

## できること
配列長を $N$ とし、モノイドの各演算と述語の判定を $O(1)$ とする。

- `DynamicLazySegmentTree<M> seg(n)`
  長さ `n` の配列を作る。長さ `len` の区間の初期集約値は `M::initial(len)`。時間・領域ともに $O(1)$
- `long long size() const`
  配列のサイズを返す。$O(1)$
- `void set(long long k, const T &x)`
  位置 `k` の値を `x` に置き換える。償却 $O(\log N)$
- `void apply(long long l, long long r, const L &op)`
  半開区間 $[l,r)$ の各要素に作用 `op` を適用する。時間・追加ノード数ともに $O(\log N)$
- `T query(long long l, long long r) const`
  半開区間 $[l,r)$ の集約値を返す。$O(\log N)$
- `T all_query() const`
  配列全体の集約値を返す。$O(1)$
- `T get(long long k) const`
  位置 `k` の値を返す。$O(\log N)$
- `long long search_right(long long l, F cond) const`
  `cond(query(l, r))` を満たす最大の `r` を返す。末尾まで成立すれば `n`。$O(\log N)$
- `long long search_left(long long r, F cond) const`
  `cond(query(l, r))` を満たす最小の `l` を返す。先頭まで成立すれば `0`。$O(\log N)$

## 使い方
`M` には `LazySegmentTree` と同じ形式で集約と作用を定義する。

- 集約値の型 `T` に対し、`f(left, right)` は左右の集約値を順に結合し、`e()` はその単位元を返す。
- 作用の型 `L` には等値比較できる型を使う。`h(old, next)` は `old` の後に `next` を適用する合成を、`l()` は恒等作用を返す。
- `g(value, op)` は集約値 `value` に作用 `op` を適用した値を返す。
- `initial(len)` は、初期状態の要素を `len` 個結合した値を返す。

初期値がすべて $1$ の配列で区間加算と区間和を扱う例を示す。

```cpp
struct AddSum {
    struct T { long long sum, len; };
    using L = long long;
    static T initial(long long len) { return {len, len}; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
    static T f(T a, T b) { return {a.sum + b.sum, a.len + b.len}; }
    static T g(T a, L x) { return {a.sum + x * a.len, a.len}; }
    static L h(L a, L b) { return a + b; }
};

DynamicLazySegmentTree<AddSum> seg(1'000'000'000'000'000'000LL);
seg.apply(10, 20, 3);
long long sum = seg.query(15, 25).sum; // 25
long long r = seg.search_right(10, [](AddSum::T v) { return v.sum <= 16; }); // 14
```
