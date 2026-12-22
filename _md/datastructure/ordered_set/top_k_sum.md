---
title: 上位K個の和を管理する
documentation_of: //datastructure/ordered_set/top_k_sum.cpp
---

## 説明
重複を許す集合に値を追加・削除しながら、上位 `K` 個の和と `K` 番目の値を求める。
`Largest = true` なら大きい順、`Largest = false` なら小さい順に数える。

## できること
値の種類数を $D$、これまでの $D$ の最大値を $D_{\max}$ とする。領域は $O(D_{\max})$。

- `TopKSum<T, SumT, Largest> ds(K = 0)`
  `K >= 0` を指定して空集合を作る。`SumT` の既定値は `long long`、`Largest` の既定値は `true`。$O(1)$
- `TopKSum b = a`
  `a` を `b` へ複製する。$O(D_{\max})$
- `TopKSum b = std::move(a)`
  `a` を `b` に移す。`a` は `K = 0` の空集合になる。$O(1)$
- `std::swap(a, b)`
  `a` と `b` を交換する。$O(1)$
- `int k() const`
  現在の基準 `K` を返す。$O(1)$
- `void set_k(int new_k)`
  `K` を `new_k` に変える。`new_k >= 0` とする。$O(\log D)$
- `int size() const`
  要素数を返す。重複分も数える。$O(1)$
- `bool empty() const`
  空なら `true`。$O(1)$
- `SumT total_sum() const`
  全要素の総和を返す。$O(1)$
- `void insert(const T& x)`
  `x` を 1 個追加する。償却 $O(\log D)$
- `bool erase_one(const T& x)`
  `x` を 1 個削除する。存在しなければ `false`。償却 $O(\log D)$
- `bool has_kth() const`
  `1 <= K && K <= size()` なら `true`。$O(1)$
- `T kth() const`
  順序に従う `K` 番目の値を返す。`has_kth()` が `true` のときに使う。$O(1)$
- `SumT sum_topk() const`
  順序に従う先頭 `min(K, size())` 個の総和を返す。$O(1)$

## 使い方
`T` はコピー構築・代入ができ、大きい順なら `>`、小さい順なら `<` で比較できる型とする。
比較で同値になる要素は和に加える値も同じにする。順序木では同値の要素がすべてなくなるまで、最初に追加した値を `kth()` の代表値とする。

`SumT` は既定構築に加えてコピーとムーブによる構築・代入ができ、`0` と `T` から構築できる型とする。`+=`、`-=`、`SumT * int` が使え、途中の積や和も収まる型を選ぶ。

```cpp
TopKSum<int, long long, false> ds(2);
for (int x : {5, 2, 2, 3}) ds.insert(x);
long long first = ds.sum_topk();
ds.set_k(3);
int third = ds.kth();
```

`first` は 4、`third` は 3 となる。

## 実装上の補足
`OrderStatisticTree` で値ごとの個数と区間の和を管理し、上位 `K` 個の和と境界値を保持する。
`T` が算術型なら、要素数が初めて 512 個を超えるまで整列済みの配列を使う。
