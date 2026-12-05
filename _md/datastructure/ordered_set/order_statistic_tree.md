---
title: 順序木(Order Statistic Tree)
documentation_of: //datastructure/ordered_set/order_statistic_tree.cpp
---

## 説明
Treap で順序付き multiset を管理する。

## できること
要素数を $N$ とする。

- `OrderStatisticTree<T, Compare, SumT> st`
  空の順序木を作る。`Compare` の既定値は `less<T>`、`SumT` の既定値は `void`。$O(1)$
- `OrderStatisticTree<T, Compare, SumT> st(values)`
  `vector<T>` から構築する。$O(N \log N)$（整列済みなら $O(N)$）
- `void reserve(int capacity)`
  ノード領域を事前確保する。
- `int size() const`
  要素数を返す（重複を含む）。$O(1)$
- `bool empty() const`
  空なら `true`。$O(1)$
- `void insert(T x)`
  `x` を 1 個追加する。期待償却 $O(\log N)$
- `bool erase_one(T x)`
  `x` を 1 個削除する。存在しなければ `false`。期待償却 $O(\log N)$
- `int count(T x) const`
  `x` の個数を返す。存在しなければ `0`。期待 $O(\log N)$
- `bool contains(T x) const`
  `x` を含むなら `true`。期待 $O(\log N)$
- `T find_by_order(int k) const`
  0-indexed で `k` 番目の値を返す（`0 <= k < size()`）。期待 $O(\log N)$
- `int order_of_key(T x) const`
  `Compare` 順で `x` より前にある要素数を返す。期待 $O(\log N)$
- `SumT sum_k(int k) const`
  `Compare` 順に先頭 `k` 個の和を返す（`SumT` 指定時）。`k <= 0` なら `0`、`k >= size()` なら全要素の和。期待 $O(\log N)$
- `SumT total_sum() const`
  全要素の和を返す（`SumT` 指定時）。$O(1)$

## 使い方
```cpp
OrderStatisticTree<long long> st;
st.insert(5);
st.insert(1);
st.insert(5);

long long x = st.find_by_order(1); // 5
int c = st.order_of_key(5);        // 1
```

和を求めるときは `SumT` に和の型を指定する。大きい順で数える・足す場合は `Compare` に `greater<T>` を使う。

```cpp
OrderStatisticTree<int, greater<int>, long long> st(vector<int>{2, 5, 5, 1});
int second = st.find_by_order(1);    // 5
long long largest_two = st.sum_k(2); // 10
```
