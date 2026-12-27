---
title: セグメント木
documentation_of: //datastructure/segmenttree/segtree.cpp
---

## 説明
点代入、区間積、左右の境界探索を扱う。
区間に作用を適用するなら遅延セグメント木、作用の合成結果だけを各点で読むなら双対セグメント木を使う。
過去の状態を参照するなら永続版、添字の範囲が広く使う位置が少ないなら動的版が適している。

## できること
配列長を $N$ とする。32 ビットの `int` では $N \le 2^{29}$ が必要。

- `SegmentTree<M> seg(n)`
  要素数 `n`、初期値が単位元の木を作る。$O(N)$
- `SegmentTree<M> seg(values)`
  初期配列 `values`（`vector<T>`）から木を構築する。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void set_raw(int k, const T &x)`
  葉の初期値を `x` に設定する。$O(1)$
- `void build()`
  設定した葉の値から木を構築する。$O(N)$
- `void set(int k, const T &x)`
  位置 `k` の値を `x` に置き換える。$O(\log N)$
- `void add(int k, const T &x)`
  位置 `k` の値を `M::f(get(k), x)` に更新する。$O(\log N)$
- `T all_query() const`
  配列全体の積を返す。$O(1)$
- `T query(int l, int r) const`
  半開区間 $[l, r)$ の積を返す。$O(\log N)$
- `int search_right(int l, F cond) const`
  `cond(query(l, r))` を満たす最大の `r` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int search_left(int r, F cond) const`
  `cond(query(l, r))` を満たす最小の `l` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `T get(int k) const` / `seg[k]`
  位置 `k` の値を返す。$O(1)$

## 使い方
初期値を 1 点ずつ指定するときは `set_raw` で葉に書き込み、最後に `build()` を 1 回呼ぶ。
構築後の点代入には親の集約値も更新する `set` を使う。
空区間の `query` は単位元を返す。

`M` に要素型 `T`、結合則を満たす二項演算 `f`、単位元を返す `e()` を定義する。非可換モノイドも使える。
`T` にはコピー構築とコピー代入が必要。デフォルト構築や等値比較は不要。
境界探索には単位元で `true` を返す述語 `cond` を渡す。一度 `false` になった後は、区間をさらに伸ばしても `false` のままとする。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

vector<long long> values = {5, 1, 2};
const SegmentTree<Monoid> seg(values);
long long total = seg.all_query(); // 8
long long sum = seg.query(1, 3);   // 3
```

BIT や静的区間クエリを含めた使い分けは[セグメント木・BIT・静的区間クエリの選び方](../../guides/range_query_guide.html)を参照。

## 実装上の補足
区間の両端から、長さが 2 のべき乗の部分木をビット演算で列挙する。
境界探索では、述語が初めて `false` を返す部分木を根から葉までたどる。左に探索するときも、積は元の配列の順に合成する。
