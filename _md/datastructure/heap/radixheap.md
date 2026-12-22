---
title: Radix Heap
documentation_of: //datastructure/heap/radixheap.cpp
---

## 説明
最後に取り出したキー以上の値だけを追加できる、非負整数キーの最小優先度付きキュー。

## できること
キー型 `K` の符号を除いたビット数を $B$、同時に保持する要素数の最大値を $H$ とする。空間計算量は $O(H+B)$。
以下では `V` を定数時間でコピーでき、最上位ビットの位置も定数時間で求められるとする。

- `RadixHeap<K, V> heap`
  空の Radix Heap を作る。$O(B)$
- `void emplace(K x, const V& val)`
  キー `x`、値 `val` の要素を追加する。`x` は最後に `pop()` で取り除いたキー以上とする。初めて `pop()` するまでの下限は `0`。償却 $O(1)$
- `pair<K, V> top() const`
  最小キーの要素を返す。同じキーなら先に追加した要素を返す。空なら未定義。$O(1)$
- `void pop()`
  `top()` が返す要素を取り除く。空なら未定義。償却 $O(B)$
- `size_t size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true` を返す。$O(1)$

最上位ビットを 1 ビットずつ探す場合は、`emplace` は償却 $O(B)$、`pop` は償却 $O(B^2)$。

## 使い方
`K` には `bool` を除く 64 ビット以下の整数型を指定し、非負のキーを追加する。
`V` はコピー構築できる型を使う。代入や大小比較は不要。

```cpp
RadixHeap<long long, int> pq;
pq.emplace(0, 0);
auto [d, v] = pq.top();
pq.pop();
```

## 実装上の補足
- キーを 4 ビットずつ区切り、空でない bucket をビット列で管理する。
- `top()` を呼んでも追加できるキーの下限は変わらない。
