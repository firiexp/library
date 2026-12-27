---
title: 4 分ヒープ
documentation_of: //datastructure/internal/quaternary_heap.cpp
---

## 説明
`BinaryHeap` と `SlopeTrick` が優先度の高い要素を取り出すために使う内部実装。`heap_detail::QuaternaryHeap<T, Compare>` は各要素に最大 4 個の子を持つヒープを配列で表す。

## できること
要素数を $N$ とする。`top`、`pop`、`replace_top` は空でないヒープに使う。

- `heap_detail::QuaternaryHeap<T, Compare> heap(values = {}, comp = Compare{})`
  `vector<T> values` から比較器 `comp` を使ってヒープを構築する。引数を省略すると空のヒープを作る。$O(N)$
- `typename std::vector<T>::const_reference top() const`
  優先度が最も高い要素を返す。$O(1)$
- `void push(T x)`
  `x` を追加する。償却 $O(\log N)$
- `void pop()`
  根の要素を削除する。$O(\log N)$
- `void replace_top(T x)`
  根の要素を削除して `x` を追加する。$O(\log N)$
- `const std::vector<T>& values() const`
  全要素を格納した配列への定数参照を返す。$O(1)$
- `std::size_t size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true` を返す。$O(1)$
- `void clear()`
  全要素を削除する。$O(N)$

## 使い方
`std::less<T>` で最大ヒープ、`std::greater<T>` で最小ヒープを作る。

```cpp
heap_detail::QuaternaryHeap<int, std::less<int>> heap({3, 8, 5});
heap.replace_top(4);
int maximum = heap.top();  // 5
```

## 実装上の補足
ヒープの大きさと要素の型に応じて、根から順に比較する方法と、葉まで子を繰り上げてから要素を持ち上げる方法を使い分ける。
`values()` が返す配列の要素は優先度順に並ぶとは限らない。
