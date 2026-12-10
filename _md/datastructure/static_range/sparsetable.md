---
title: Sparse Table
documentation_of: //datastructure/static_range/sparsetable.cpp
---
## 説明
結合則と冪等性を満たす演算に対する静的 RMQ/区間クエリを扱う Sparse Table である。

## できること
配列長を $N$、`F::f` を $O(1)$ とする。

- `SparseTable<F> st`
  空の Sparse Table を作る。$O(1)$
- `SparseTable<F> st(v)`
  配列 `v` から前処理済み Sparse Table を作る。時間・領域ともに $O(N\log N)$
- `void build(const vector<T> &v)`
  配列 `v` から前処理する。時間・領域ともに $O(N\log N)$
- `T query(int l, int r) const`
  半開区間 `[l, r)` の集約値を返す。$O(1)$

## 使い方
`F` に `using T` と `static T f(T, T)` を定義して使う。

```cpp
struct F {
    using T = int;
    static T f(T a, T b) { return min(a, b); }
};

SparseTable<F> st(a);
int ans = st.query(l, r);
```

## 実装上の補足
長さ $2^i$ ごとに、配列内に収まる区間の集約値を $N-2^i+1$ 個ずつ、1本の配列に並べる。
