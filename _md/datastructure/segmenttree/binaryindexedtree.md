---
title: Binary Indexed Tree(BIT)
documentation_of: //datastructure/segmenttree/binaryindexedtree.cpp
---

## 説明
可換群上の列に対して、点加算と区間和を扱う。
逆元がなくても、可換モノイドなら前からの累積 $[0, x)$ を扱える。
`T()` と `T(0)` が単位元を表し、`+=` が集約演算を行う型を使う。
例えば LIS に使う最大値の集約も可換な演算である。一般の非可換演算には対応しない。

## できること
配列長を $N$ とする。

- `BIT<T>()` : 空の列を作る。$O(1)$
- `BIT<T>(n)` : 長さ `n` の単位元で初期化する。$O(N)$
- `BIT<T>(values)` : 配列から構築する。$O(N)$
- `size() const` : 配列長を返す。$O(1)$
- `get(k) const` / `bit[k]` : `k` 番目の要素の値を返す。`T` の減算を使う。$O(\log N)$
- `set(k, x)` : `k` 番目の要素を `x` に置き換える。`T` の減算を使う。$O(\log N)$
- `add(k, x)` : `k` 番目の要素に `x` を加算する。$O(\log N)$
- `add_difference(l, r, x)` : `l` 番目に `x` を足し、`r` 番目から `x` を引く。`0 <= l <= r <= N` で使い、`r == N` のときは引かない。空区間では何もしない。$O(\log N)$
- `sum(k) const` : 半開区間 $[0, k)$ の和を求める。$O(\log N)$
- `sum(l, r) const` : 半開区間 $[l, r)$ の和を求める。`0 <= l <= r <= N` で使い、空区間は単位元を返す。`T` の減算を使う。$O(\log N)$
- `lower_bound(x) const` : 累積和が単調非減少のとき、`sum(i + 1) >= x` となる最小の 0-indexed の添字 `i` を返す。`x <= 0` なら `0`、全体の和が `x` に届かなければ `N` を返す。$O(\log N)$

## 使い方
各要素が非負なら `lower_bound` を使える。
差分列を持つ場合は、`add_difference(l, r, x)` で元の列の $[l, r)$ に `x` を加算し、`sum(i + 1)` で元の列の `i` 番目の値を取得できる。

```cpp
BIT<long long> bit(vector<long long>{1, 0, 2});
int pos = bit.lower_bound(3);      // 2
int missing = bit.lower_bound(4);  // 3
```

セグメント木や静的区間クエリとの使い分けは[セグメント木・BIT・静的区間クエリの選び方](../../guides/range_query_guide.html)を参照。
