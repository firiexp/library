---
title: 併合・一括加算付きヒープ(Leftist Heap)
documentation_of: //datastructure/heap/leftist_heap.cpp
---

## 説明
複数の最小ヒープを管理し、ヒープの併合と優先度への一括加算を扱う。
要素には復元用の ID を付けられる。同じ優先度では小さい ID を選ぶ。

## できること
全ヒープに含まれる要素数を $H$、その最大値を $H_{\max}$ とする。領域は $O(m+H_{\max})$、要素数の上限は全ヒープ合わせて `INT_MAX`。
ヒープ番号には `0 <= i < m`、`0 <= j < m` を満たす整数を使う。優先度の型を `T` とする。

- `LeftistHeap<T> heap(int m)`：空のヒープを `m` 個作る。`m >= 0` が必要。$O(m)$
- `void push(int i, const T &value, int id = -1)`：優先度 `value`、ID `id` の要素を追加する。優先度・ID が同じ要素も別々に保持する。償却 $O(\log H)$
- `T top(int i) const`：空でないヒープの最小の優先度を返す。$O(1)$
- `pair<T, int> top_with_id(int i) const`：空でないヒープの最小要素を `{優先度, ID}` で返す。$O(1)$
- `void pop(int i)`：空でないヒープから最小要素を 1 個削除する。$O(\log H)$
- `void meld(int i, int j)`：`j` の全要素を `i` に移し、`j` を空にする。`i == j` なら何もしない。$O(\log H)$
- `void add_all(int i, const T &delta)`：ヒープ `i` の全要素の優先度に `delta` を加算する。ID は変えない。空なら何もしない。優先度の大小関係を保ち、加算後の優先度が `T` に収まる `delta` を使う。$O(1)$
- `int size(int i) const`：要素数を返す。$O(1)$
- `bool empty(int i) const`：空かを返す。$O(1)$

## 使い方
通常は `LeftistHeap<long long>` のように数値型を指定する。
独自型にはコピー構築・コピー代入、比較 `<` と加算 `+=` が必要。`T{}` を加算の単位元とする。
組み込みの整数型以外では、遅延伝播のためにまとめた加算量や中間値も `T` に収まる必要がある。

```cpp
LeftistHeap<long long> heap(2);
heap.push(0, 8, 42);
heap.push(1, 5, 17);
heap.add_all(0, -3);
heap.meld(0, 1);
auto best = heap.top_with_id(0); // {5, 17}
heap.pop(0);
auto next = heap.top_with_id(0); // {5, 42}
```

ID は利用者が指定する識別子で、内部のノード番号とは独立している。
ノードを再利用しても、生存する要素の ID は変わらない。併合後の `j` は空のヒープとして再利用できる。

## 実装上の補足
最大 256 要素の二分ヒープを 1 ノードにまとめ、部分木のノード数を重みとする Leftist Heap で管理する。
追加中のノードが満杯になると木に併合する。一括加算には遅延伝播を使う。
空になったノードは再利用し、要素が減った二分ヒープの配列は必要に応じて縮める。
