---
title: 点更新・区間頻度
documentation_of: //datastructure/range_statistics/point_set_range_frequency.cpp
---

## 説明
配列の要素を更新し、指定した値が区間内に何個あるかを求める。更新値を事前に登録する必要はない。

## できること
配列長を $N$ とする。

- `PointSetRangeFrequency<T> rf(a)`
  配列 `a` から構築する。期待 $O(N\log N)$ 時間、$O(N)$ 領域
- `void set(int p, const T& x)`
  `a[p]` を `x` に更新する。償却で期待 $O(\log N)$
- `int freq(int l, int r, const T& x) const`
  半開区間 `[l, r)` 内の `x` の個数を返す。空区間や存在しない値なら `0`。期待 $O(\log N)$
- `typename vector<T>::const_reference get(int p) const`
  現在の `a[p]` を返す。`T` が `bool` なら値を、それ以外なら定数参照を返す。$O(1)$
- `int size() const`
  配列長を返す。$O(1)$

## 使い方
`T` には `int` や `long long` など、`<` で比較できる型を使う。

```cpp
PointSetRangeFrequency<long long> rf({4, 2, 4});
int count = rf.freq(0, 3, 4); // 2
rf.set(1, 1000000000000LL);
int next = rf.freq(1, 3, 1000000000000LL); // 1
```

区間内の順位・重み和も必要で、更新値を事前登録できる場合は `DynamicWeightedWaveletMatrix` を使う。

## 実装上の補足
`bool` を除く 64 ビット以下の整数型では出現回数に応じて位置を連結リストや整列配列で管理する。頻度の高い値にはビット列と BIT を使い、移行時には $O(N)$ 時間かかる。ビット列を割り当てない大きな集合や他の型では、`(値, 位置)` を `OrderStatisticTree` で管理する。
