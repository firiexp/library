---
title: 動的列（ブロック AVL 木）
documentation_of: //datastructure/ordered_set/packed_avl_sequence.cpp
---

## 説明
要素の挿入・削除と、区間の反転・作用・集約を扱う動的列。集約演算が可換なモノイドに使う。

## できること
列の要素数 $N$ は `int` に収まる必要がある。位置は 0-indexed、区間は半開区間 $[l, r)$ とする。
`M` は集約と作用を定義する型で、各演算は $O(1)$ とする。

- `PackedAVLSequence<M> tr`
  空の列を作る。$O(1)$
- `PackedAVLSequence<M> tr(a)`
  配列 `vector<T> a` から列を作る。$O(N)$
- `int size() const`
  要素数を返す。$O(1)$
- `void reserve(int n)`
  `n` 要素を目安に領域を確保する。$O(n)$
- `void insert(int k, const T& value)`
  位置 `k`（`0 <= k <= size()`）に `value` を挿入する。償却 $O(\log N)$
- `void erase(int k)`
  位置 `k`（`0 <= k < size()`）の要素を削除する。償却 $O(\log N)$
- `void reverse(int l, int r)`
  $[l, r)$ を反転する。償却 $O(\log N)$
- `void apply(int l, int r, const L& f)`
  $[l, r)$ の各要素に作用 `f` を適用する。$O(\log N)$
- `T fold(int l, int r) const`
  $[l, r)$ の集約値を返す。空区間なら `M::e()`。$O(\log N)$
- `vector<T> to_vector()`
  現在の列を配列にして返す。$O(N)$

## 使い方
テンプレート引数 `M` に次の型と静的メンバ関数を定義する（恒等作用は不要）。

- `M::T`: 要素と集約値の型
- `M::L`: 作用の型
- `M::e()`: 集約の単位元
- `M::f(a, b)`: 結合則と交換則を満たす集約演算
- `M::g(a, x)`: 集約値 `a` に作用 `x` を適用した値（$g(f(a, b), x) = f(g(a, x), g(b, x))$ を満たす）
- `M::h(x, y)`: `x`、`y` の順に適用する合成作用

区間加算・区間和を扱う例は次の通り。

```cpp
struct AddSum {
    using T = pair<long long, int>;
    using L = long long;
    static T e() { return {0, 0}; }
    static T f(T a, T b) { return {a.first + b.first, a.second + b.second}; }
    static T g(T a, L x) { return {a.first + x * a.second, a.second}; }
    static L h(L x, L y) { return x + y; }
};

PackedAVLSequence<AddSum> tr;
tr.insert(0, {2, 1});
tr.insert(1, {7, 1});
tr.apply(0, 2, 3);
tr.reverse(0, 2);
tr.erase(1);
auto sum = tr.fold(0, 1).first;  // 10
```

## 実装上の補足
AVL 木の葉に最大64要素をまとめ、内部節点に左部分木の要素数を保存する。
削除や反転で葉が細かく分かれると、列を再構築する。列の最大長と `reserve` に渡した値の最大値を $K$ とすると、使用領域は $O(K)$。

直近の反転を保留し、挿入や削除の位置を読み替える。保留中の区間をもう一度反転すると、二つの反転が打ち消し合う。
区間作用と区間集約では、対象を木の上の高々二つの区間に分ける。集約演算が可換なので、要素の順序を無視できる。
`fold` は遅延中の作用を集約値に適用し、木を変更しない。

反転区間が左右の部分木にまたがるときは、両端の葉までの経路をたどる。
両端の葉で要素を移し替え、経路から外れた部分木を高さの低い順に結合する。
