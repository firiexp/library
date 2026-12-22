---
title: 併合・一括加算付きヒープ(Leftist Heap)
documentation_of: //datastructure/heap/leftist_heap.cpp
---

## 説明
複数の最小ヒープを管理し、ヒープの併合と優先度への一括加算を扱う。
要素には復元用のIDを付けられる。同じ優先度では小さいIDを選ぶ。

## できること
全ヒープに含まれる要素数を $H$、その最大値を $H_{\max}$ とする。領域は $O(m+H_{\max})$、要素数の上限は全ヒープ合わせて `INT_MAX`。
優先度のコピー・比較・加算は $O(1)$ とする。
ヒープ番号は `0 <= i < m` とし、`top`・`top_with_id`・`pop` は空でないヒープに対して呼ぶ。

- `LeftistHeap<T> heap(int m)`：空のヒープを `m` 個作る。$O(m)$
- `void push(int i, const T &value, int id = -1)`：優先度 `value`、ID `id` の要素を追加する。優先度・IDが同じ要素も別々に保持する。償却 $O(\log H)$
- `T top(int i) const`：最小の優先度を返す。$O(1)$
- `pair<T, int> top_with_id(int i) const`：最小要素の `{優先度, ID}` を返す。$O(1)$
- `void pop(int i)`：最小要素を1個削除する。$O(\log H)$
- `void meld(int i, int j)`：`j` の全要素を `i` に移し、`j` を空にする。`i == j` なら何もしない。$O(\log H)$
- `void add_all(int i, const T &delta)`：ヒープ `i` の全要素の優先度に `delta` を加算する。IDは変えない。空なら何もしない。$O(1)$
- `int size(int i) const`：要素数を返す。$O(1)$
- `bool empty(int i) const`：空かを返す。$O(1)$

## 使い方
通常は `LeftistHeap<long long>` のように数値型を指定する。
独自型にはコピー構築・コピー代入、比較 `<` と加算 `+=` が必要。`T{}` を加算の単位元とする。
加算は優先度の大小関係を保ち、優先度・遅延値・中間値が `T` に収まる必要がある。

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

IDは利用者が指定する識別子で、内部のノード番号とは独立している。
削除ノードを再利用しても、生存する要素のIDは変わらない。併合後の `j` は空のヒープとして再利用できる。

## 実装上の補足
Leftist Heap の右の子をたどって併合し、一括加算には遅延伝播を使う。
削除したノードは再利用する。`pop` で要素数が減っても、確保した領域は解放しない。
