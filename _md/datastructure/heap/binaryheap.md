---
title: 総和付き二分ヒープ
documentation_of: //datastructure/heap/binaryheap.cpp
---

## 説明
優先度の高い要素を取り出しながら、残っている要素の総和を求められる。

## できること
要素数を $N$ とする。

- `BinaryHeap<T> pq`
  空の最大ヒープを作る。$O(1)$
- `BinaryHeap<T, Compare, SumT> pq(values, comp)`
  `vector<T> values` から比較器 `comp` を使ってヒープを構築する。`comp` は省略できる。$O(N)$
- `void push(T x)`
  `x` を追加する。償却 $O(\log N)$
- `T top() const`
  優先度が最も高い要素を返す。空でないときに使う。$O(1)$
- `void pop()`
  `top()` の要素を1つ削除する。空でないときに使う。$O(\log N)$
- `SumT sum() const`
  要素の総和を返す。空なら 0。$O(1)$
- `std::size_t size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true` を返す。$O(1)$
- `void clear()`
  全要素を削除する。$O(N)$

## 使い方
`Compare` の既定値は `std::less<T>`（最大ヒープ）。最小ヒープにするには `std::greater<T>` を指定する。
総和の型 `SumT` の既定値は `std::common_type_t<T, long long>`。

```cpp
BinaryHeap<int, std::greater<int>> pq({3, 8});
pq.push(5);
int minimum = pq.top();  // 3
pq.pop();
long long remaining = pq.sum();  // 13
```
