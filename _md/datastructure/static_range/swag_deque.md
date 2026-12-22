---
title: SWAG Deque
documentation_of: //datastructure/static_range/swag_deque.cpp
---
## 説明
両端キューへの追加・削除と、先頭から末尾までのモノイド積の取得を扱う。
非可換な演算でも要素の順序を保つ。

## できること
モノイド演算と要素のコピー・ムーブを $O(1)$ とする。同時に入る要素数の最大値を $N$ とすると、領域は $O(N)$。

- `TwoStackDeque<G> deq`
  空の deque を作る。$O(1)$
- `size_t size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true` を返す。$O(1)$
- `void push_front(const T& v)`
  先頭に `v` を追加する。償却 $O(1)$
- `void push_back(const T& v)`
  末尾に `v` を追加する。償却 $O(1)$
- `void pop_front()`
  先頭を 1 つ削除する。空なら何もしない。償却 $O(1)$
- `void pop_back()`
  末尾を 1 つ削除する。空なら何もしない。償却 $O(1)$
- `T fold() const`
  deque 全体の積を返す。空なら `G::e()`。$O(1)$

## 使い方
`G` に `using T`、`static T f(T, T)`、`static T e()` を定義して使う。
`T` はコピーとムーブによる構築・代入ができる型とする。既定構築は不要。
`f(a, b)` はこの順での積を返し、結合則を満たすものとする。`e()` は単位元を返す。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

TwoStackDeque<Monoid> deq;
deq.push_front(3);
deq.push_back(5);
long long x = deq.fold();
while (!deq.empty()) deq.pop_front();
```

## 実装上の補足
左右のスタックに要素と累積積を持つ。削除する側が空なら、反対側のスタックから削除対象を除いた要素を左右にほぼ等分する。
