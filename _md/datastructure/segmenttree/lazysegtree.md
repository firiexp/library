---
title: 遅延セグメント木(Lazy Segment Tree)
documentation_of: //datastructure/segmenttree/lazysegtree.cpp
---

## 説明
列の区間更新・区間集約と、単調な条件を満たす区間の左右境界探索を扱う。

## できること
配列長を $N$ とする。32 ビットの `int` では $N \le 2^{29}$ が必要。

- `LazySegmentTree<M> seg(n)`
  要素数 `n`、初期値が単位元の遅延セグメント木を作る。$O(N)$
- `LazySegmentTree<M> seg(values)`
  初期配列 `values`（`vector<T>`）から木を構築する。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void set_raw(int k, const T &x)`
  葉 `k` の初期値を `x` にする。$O(1)$
- `void build()`
  初期値から木を構築する。$O(N)$
- `void set(int k, const T &x)`
  位置 `k` の値を `x` に更新する。$O(\log N)$
- `void apply(int l, int r, const L &x)`
  半開区間 $[l, r)$ に作用素 `x` を適用する。$O(\log N)$
- `T all_query() const`
  配列全体の集約値を返す。$O(1)$
- `T get(int k)`, `seg[k]`
  位置 `k` の値を返す。$O(\log N)$
- `T query(int l, int r)`
  半開区間 $[l, r)$ の集約値を返す。$O(\log N)$
- `int search_right(int l, F cond)`
  `cond(query(l, r))` を満たす最大の `r` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int search_left(int r, F cond)`
  `cond(query(l, r))` を満たす最小の `l` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）

## 使い方
初期値を 1 点ずつ指定するときは `set_raw` で葉に書き込み、最後に `build()` を 1 回呼ぶ。
構築後の点代入には親の集約値も更新する `set` を使う。
空区間の `query` は単位元を返す。

モノイド構造体 `M` に次を定義して渡す。
- 要素の型 `T`
- `T` の単位元 `e`
- 作用素の型 `L`
- `L` の単位元 `l`
- $f : T \times T \to T$ 要素同士のマージ
- $g : T \times L \to T$ 要素と作用素のマージ
- $h : L \times L \to L$ 作用素同士のマージ

境界探索には単位元で `true` を返す述語 `cond` を渡す。一度 `false` になった後は、区間をさらに伸ばしても `false` のままとする。
左右どちらに探索しても、積は元の配列の順に合成する。

区間加算・区間和なら次のように定義する。各要素の初期値は `{値, 1}` とする。

```cpp
struct Monoid {
    struct T { long long sum; int len; };
    using L = long long;
    static T f(T a, T b) { return {a.sum + b.sum, a.len + b.len}; }
    static T g(T a, L x) { return {a.sum + x * a.len, a.len}; }
    static L h(L a, L b) { return a + b; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
};

vector<Monoid::T> values = { {2, 1}, {4, 1}, {1, 1} };
LazySegmentTree<Monoid> seg(values);
seg.apply(0, 2, 2);
long long total = seg.all_query().sum; // 11
long long value = seg[1].sum;          // 6
```

作用素の合成順は `h(古い作用, 新しい作用)` である。
`T` と `L` にはコピー構築とコピー代入が必要で、`L` は `==` で単位元と比較できる型にする。
他の代表的なモノイド定義と境界探索の例は[遅延セグメント木の代表的なモノイド定義と境界探索](../../guides/lazy_segtree_monoids.html)を参照。

旧メンバ `height` と `push_range` は廃止した。`pending_height` はこれまでに作用を適用した部分木の高さの最大値を表す。

## 実装上の補足
区間をビット演算で部分木に分解し、境界をまたぐ祖先の遅延作用を伝播する。
長さ 1 の区間では分解を省き、配列長が 2 のべき乗のときは全区間の更新を根に直接適用する。
境界探索では、述語が初めて `false` を返す部分木を、作用を伝播しながら根から葉までたどる。
