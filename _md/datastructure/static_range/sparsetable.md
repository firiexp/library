---
title: Sparse Table
documentation_of: //datastructure/static_range/sparsetable.cpp
---

## 説明
静的配列の区間最小値など、結合則と冪等性を満たす演算の区間集約を定数時間で求める。可換性は必要ない。

## できること
配列長を $N$ とし、演算 `F::f` を $O(1)$ とする。

- `SparseTable<F> st`
  空の表を作る。$O(1)$
- `SparseTable<F> st(v)`
  配列 `v` から表を作る。時間・領域ともに $O(N\log\log N)$
- `void build(const vector<T> &v)`
  配列 `v` から表を作り直す。時間・領域ともに $O(N\log\log N)$
- `T query(int l, int r) const`
  半開区間 $[l,r)$ の要素を添字の昇順に集約した値を返す。`0 <= l < r <= N` とする。$O(1)$

## 使い方
`F` に `using T` と `static T f(T, T)` を定義する。冪等性は任意の `x` について `f(x, x) == x` が成り立つことを指す。

```cpp
struct F {
    using T = int;
    static T f(T a, T b) { return min(a, b); }
};

SparseTable<F> st({5, 2, 4, 1});
int ans = st.query(0, 3); // 2
```

他の区間クエリとの使い分けは[セグメント木・BIT・静的区間クエリの選び方](../../guides/range_query_guide.html)を参照。

## 実装上の補足
大きな配列では $\log N$ 程度のブロック幅 $B$ で 2 段構成の Sparse Table を作り、長い区間はブロック境界から始まる表だけを持つことで構築と領域を $O(N\log\log N)$ に抑える。
長いクエリも両端と内側ブロックを左から順に結合するため、可換でない冪等演算にも使える。
