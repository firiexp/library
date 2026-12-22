---
title: SWAG
documentation_of: //datastructure/static_range/swag.cpp
---

## 説明
キューへの追加・削除と、キュー全体のモノイド積の取得を扱う。
非可換な演算でも先頭から末尾の順に集約する。

## できること
モノイド演算と要素のコピーを $O(1)$ とする。キューに同時に入る要素数の最大値を $N$ とすると、領域は $O(N)$。

- `SWAG<G> q` : 空のキューを作る。`G::T`、結合演算 `G::f(a, b)`、単位元 `G::e()` を定義する。$O(1)$
- `size_t size() const` : 要素数を返す。$O(1)$
- `bool empty() const` : 空なら `true` を返す。$O(1)$
- `push(v)` : 末尾に追加する。償却 $O(1)$
- `pop()` : 先頭を削除する。空でないときに使う。償却 $O(1)$
- `fold()` : 全要素の積を返す。空なら単位元を返す。$O(1)$

## 使い方
`G::T` はコピー構築できる型とする。代入演算子は不要。
`G::f(a, b)` はこの順での積を、`G::e()` は単位元を `G::T` で返す。

整数の加算なら次のように定義する。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

SWAG<Monoid> q;
q.push(3);
q.push(5);
long long sum = q.fold();
while (!q.empty()) q.pop();
```

## 実装上の補足
2 本のスタックを使い、入力側には各要素と全体の積、出力側には各位置から末尾までの積を持つ。
要素のデストラクタが自明で代入できるときは、入力側の配列を出力側に移して累積積を上書きする。
