---
title: Binary Trie
documentation_of: //datastructure/ordered_set/binarytrie.cpp
---

## 説明
非負整数の多重集合を管理し、指定した値との XOR が小さい順に要素を選べる。全要素への XOR 更新にも対応する。

## できること
`T` は `bool` 以外の組込み整数型とし、ビット数 $X$ は $0$ 以上 `numeric_limits<T>::digits` 以下とする。
値と XOR の引数、`bound` は $0$ 以上 $2^X$ 未満とし、重複を含む要素数は `int` に収まること。

初期列の長さを $N$、同時に保持する値の種類数の最大値を $D$ とする。事前確保分を除いた使用領域は $O(D)$。

- `Binarytrie<T, X> trie`
  空の多重集合を作る。$O(1)$
- `Binarytrie<T, X> trie(v)`
  `vector<T> v` の全要素を重複も含めて登録する。時間 $O(NX)$、領域 $O(N)$
- `Binarytrie<T, X>::from_sorted(v)`
  昇順の `v` から多重集合を作る。初期列に $D$ 種類の値があるとき、時間 $O(N + DX)$、領域 $O(D)$
- `void reserve(int n)`
  あと `n` 個の値を追加するための領域を確保する。再確保にかかる時間は $O(D)$
- `void add(T x, int k = 1)`
  `x` を `k` 個追加する。$k \ge 0$ とする。償却 $O(X)$
- `bool erase(T x, int k = 1)`
  `x` を `k` 個削除して `true` を返す。個数が足りなければ集合を変えずに `false` を返す。$k \ge 0$ とする。償却 $O(X)$
- `int count(T x) const`
  `x` の個数を返す。$O(X)$
- `bool contains(T x) const`
  `x` が 1 個以上あるかを返す。$O(X)$
- `bool empty() const`
  空かどうかを返す。$O(1)$
- `int size() const`
  重複を含む要素数を返す。$O(1)$
- `void xor_all(T mask)`
  各要素 `a` を `a ^ mask` に更新する。$O(1)$
- `T xor_min(T x) const`
  `a ^ x` の最小値を返す。集合は空でないこと。$O(X)$
- `T min_element(T x = 0) const`
  `a ^ x` が最小となる要素 `a` を返す。集合は空でないこと。$O(X)$
- `T max_element(T x = 0) const`
  `a ^ x` が最大となる要素 `a` を返す。集合は空でないこと。$O(X)$
- `T kth_element(int k, T xor_mask = 0) const`
  `a ^ xor_mask` が小さい順に重複も含めて 0 始まりで数え、`k` 番目の要素 `a` を返す。`0 <= k < size()` とする。$O(X)$
- `int count_less(T bound, T xor_mask = 0) const`
  `(a ^ xor_mask) < bound` を満たす要素数を返す。$O(X)$

## 使い方
集合として使うときは `contains` で重複を避ける。

```cpp
Binarytrie<unsigned, 30> trie({1, 4, 7});
if (!trie.contains(4)) trie.add(4);
trie.min_element(3);  // 1
trie.xor_min(3);      // 2
```

`xor_all` は呼び出した時点の要素だけを更新する。

```cpp
Binarytrie<unsigned, 8> values({1, 4, 4, 7});
values.kth_element(1, 3);  // 7
values.count_less(5, 3);   // 2
values.xor_all(3);         // {2, 4, 7, 7}
values.add(1);
values.min_element();      // 1
values.count(7);           // 2
```

## 実装上の補足
4 ビットずつ分岐する圧縮トライで、上位ビットから一部の節点を直接引けるようにする。
削除した節点の領域は再利用するため、内部配列の添字を識別子として保存しない。
