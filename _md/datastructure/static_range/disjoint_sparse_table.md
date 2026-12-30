---
title: Disjoint Sparse Table
documentation_of: //datastructure/static_range/disjoint_sparse_table.cpp
---

## 説明
更新のない配列で区間積を求める。演算が結合則を満たせば、可換性も冪等性も要らない。

## できること
配列長 $N$ は `int` に収まるとする。要素型 `T` のデフォルト構築、コピー、積の計算にかかる時間を $O(1)$ とする。

- `DisjointSparseTable<F> dst`
  空の表を作る。$O(1)$
- `DisjointSparseTable<F> dst(v)`
  配列 `v` から構築する。時間・領域ともに $O(N \log\log N)$
- `void build(const vector<T>& v)`
  配列 `v` で再構築する。時間・領域ともに $O(N \log\log N)$
- `T query(int l, int r) const`
  半開区間 $[l, r)$ の積を配列順に求める。`l >= r` なら `F::e()` を返す。$O(1)$

## 使い方
`F` に要素型 `T`、積を求める `static T f(T, T)`、単位元を返す `static T e()` を定義する。

```cpp
struct F {
    using T = int;
    static T f(T a, T b) { return min(a, b); }
    static T e() { return 1 << 30; }
};

DisjointSparseTable<F> dst(a);
int x = dst.query(l, r);
```

## 実装上の補足
配列を長さ $\Theta(\log N)$ のブロックに分け、各ブロックの中に Disjoint Sparse Table を作る。ブロックごとの積を並べた配列にも同じ表を作る。
各ブロックでは、先頭から各要素までの積と、各要素から末尾までの積も求めておく。

区間が複数のブロックにまたがるときは、両端のブロックから必要な部分だけを取り、間にあるブロックの積と合わせる。
