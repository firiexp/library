---
title: Binary Trie
documentation_of: //datastructure/ordered_set/binarytrie.cpp
---

## 説明
非負整数の多重集合で、各要素と指定した値との `xor` の最小値や順位を求める。
全要素への `xor` 更新にも対応する。

## できること
$X$ は値のビット数、$N$ は構築時の要素数とする。
同時に保持する値が最大 $D$ 種類なら、葉と分岐ノードの保存に使う領域は事前確保分を除いて $O(D)$。
重複を含む要素数は `int` に収まる必要がある。

- `Binarytrie<T, X> trie`
  `X` bit の整数を扱う trie を作る。$O(1)$
- `Binarytrie<T, X> trie(v)`
  `vector<T> v` の要素を入れた trie を作る。重複はそのまま個数として入る。$O(NX)$
- `Binarytrie<T, X>::from_sorted(v)`
  昇順の `v` から trie を作る。`v` に含まれる値が $D$ 種類のとき $O(N + DX)$
- `void reserve(int n)`
  今後 `n` 個挿入する想定でノード領域を事前確保する。
- `void add(T x, int k = 1)`
  `x` を `k` 個追加する。`k >= 0` を前提とする。償却 $O(X)$
- `bool erase(T x, int k = 1)`
  `x` を `k` 個削除する。個数が足りなければ `false`。`k >= 0` を前提とする。償却 $O(X)$
- `int count(T x)`
  `x` の個数を返す。$O(X)$
- `bool contains(T x)`
  `x` が 1 個以上あるかを返す。$O(X)$
- `bool empty()`
  空集合かを返す。$O(1)$
- `int size()`
  要素数を返す。$O(1)$
- `void xor_all(T mask)`
  現在の全要素を `a xor mask` に更新する。$O(1)$
- `T xor_min(T x)`
  集合内の要素との `xor` の最小値を返す。空集合では使わない。$O(X)$
- `T min_element(T x = 0)`
  `a xor x` が最小となる要素 `a` を返す。`x = 0` なら通常の最小値。$O(X)$
- `T max_element(T x = 0)`
  `a xor x` が最大となる要素 `a` を返す。`x = 0` なら通常の最大値。$O(X)$
- `T kth_element(int k, T xor_mask = 0) const`
  `a xor xor_mask` が小さい順で `k` 番目の元要素 `a` を返す。重複も数え、`0 <= k < size()` を前提とする。$O(X)$
- `int count_less(T bound, T xor_mask = 0) const`
  `a xor xor_mask < bound` を満たす要素数を返す。$O(X)$

## 使い方
値・xor の引数・`bound` は非負の `X` bit 整数とする。
集合として使うなら、挿入前に `contains(x)` を見て重複を避ける。

```cpp
vector<unsigned int> init = {1, 4, 7};
Binarytrie<unsigned int, 30> trie(init);
trie.reserve(q);
if (!trie.contains(x)) trie.add(x);
unsigned int ans = trie.min_element(q);
```

`{1, 4, 4, 7}` を入れた trie では、`kth_element(1, 3)` は `7`、`count_less(5, 3)` は `2` を返す。
`kth_element(0, mask)` は `min_element(mask)`、`kth_element(size() - 1, mask)` は `max_element(mask)` に一致する。

```cpp
Binarytrie<unsigned, 8> values({1, 4, 4});
values.xor_all(3);
values.add(1);
auto smallest = values.min_element();
auto count = values.count(7);
```

更新後の要素は `{2, 7, 7}`、挿入後は `{1, 2, 7, 7}` となる。`smallest` は `1`、`count` は `2`。

## 実装上の補足
4ビットごとに分岐し、子が1つしかない経路を圧縮する。子が2つのときはその2つだけを格納し、3つ以上なら16個の分岐先を持つ表を使う。
削除したノードの領域は再利用するため、`nodes`、`forks`、`keys` の添字を識別子として保存しない。
`xor_all` は累積 `xor` を保持して $O(1)$ で処理する。
