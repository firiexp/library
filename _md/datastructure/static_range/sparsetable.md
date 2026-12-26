---
title: Sparse Table
documentation_of: //datastructure/static_range/sparsetable.cpp
---

## 説明
静的配列の区間最小値など、結合則と冪等性を満たす演算の区間集約を定数時間で求める。可換性は必要ない。

## できること
配列長を $N$ とし、要素の型 `T` のコピーと演算 `F::f` にかかる時間を $O(1)$ とする。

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

## 実装上の補足
長さが 2 のべき乗の区間について集約値を持つ。大きな配列では $\log N$ 程度の 2 のべき乗をブロック幅 $B$ とする。
長さ $B$ 以下の区間は全開始位置に対して $O(N\log B)$ 個、それより長い区間はブロック境界から始まるものだけを $O((N/B)\log N)$ 個保存する。

長さが $2B$ 以上のクエリでは、両端の長さ $B$ の区間と、内側に収まるブロック全体を左から順に結合する。重なる部分の集約値を続けて 2 回使っても、冪等性により結果は変わらない。
