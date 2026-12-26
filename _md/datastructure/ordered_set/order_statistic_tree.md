---
title: 順序木(Order Statistic Tree)
documentation_of: //datastructure/ordered_set/order_statistic_tree.cpp
---

## 説明
重複を許す順序付き集合で、要素の順位や指定した順位の値を求める。

## できること
重複を含む要素数を $N$、`Compare` で区別できる値の種類数を $D$、その最大値を $D_{\max}$ とする。

- `OrderStatisticTree<T, Compare, SumT> st`
  空の順序木を作る。`Compare` の既定値は `less<T>`、`SumT` の既定値は `void`。$O(1)$
- `OrderStatisticTree<T, Compare, SumT> st(values)`
  `vector<T>` から構築する。$O(N \log N)$（整列済みなら $O(N)$）
- `void reserve(int capacity)`
  `capacity` 種類の値を格納する領域を事前に確保する。再確保時は $O(D_{\max})$
- `int size() const`
  重複を含む要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true`。$O(1)$
- `void insert(const T& x)`
  `x` を 1 個追加する。償却 $O(\log D)$
- `bool erase_one(const T& x)`
  `x` を 1 個削除する。存在しなければ `false`。償却 $O(\log D)$
- `int count(const T& x) const`
  `x` の個数を返す。存在しなければ `0`。$O(\log D)$
- `bool contains(const T& x) const`
  `x` を含むなら `true`。$O(\log D)$
- `T find_by_order(int k) const`
  0-indexed で `k` 番目の値を返す（`0 <= k < size()`）。$O(\log D)$
- `int order_of_key(const T& x) const`
  `Compare` 順で `x` より前にある要素数を返す。$O(\log D)$
- `SumT sum_k(int k) const`
  `Compare` 順に先頭 `k` 個の和を返す（`SumT` 指定時）。`k <= 0` なら `0`、`k >= size()` なら全要素の和。$O(\log D)$
- `SumT total_sum() const`
  全要素の和を返す（`SumT` 指定時）。$O(1)$

## 使い方
比較関数を渡すときは `st(cmp)` または `st(values, cmp)` とする。
`Compare` で同値の要素が複数あるときは、最後の 1 個を削除するまで最初に追加した値を代表値とする。`find_by_order` は代表値を返し、和には代表値を個数分だけ加える。

和を求めるときは `T` から変換できて `+=`・`-=` と `int` 倍が使え、途中の和も収まる型を `SumT` に指定する。大きい順で数えるには `greater<T>` を使う。

```cpp
OrderStatisticTree<int, greater<int>, long long> st(vector<int>{2, 5, 1});
st.insert(5);
int second = st.find_by_order(1);
int rank = st.order_of_key(2);
long long largest_two = st.sum_k(2);
```

`second` は 5、`rank` は 2、`largest_two` は 10 となる。
他の順序付き集合・動的列との使い分けは[順序付き集合・動的列の選び方](../../guides/ordered_set_guide.html)を参照。

## 実装上の補足
B+ 木の葉に値と個数をまとめ、内部ノードには子ごとの末尾の値と要素数を持つ。`SumT` を指定したときだけ、子ごとの和も持つ。
