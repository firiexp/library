---
title: 点更新・区間頻度
documentation_of: //datastructure/range_statistics/point_set_range_frequency.cpp
---

## 説明
配列の要素を更新し、指定した値が区間内に何個あるかを求める。更新値の事前登録は不要で、直前の答えから次の更新値が決まる場合も使える。

## できること
配列長を $N$ とする。

- `PointSetRangeFrequency<T> rf(a)` : 配列 `a` から構築する。期待 $O(N\log N)$ 時間、$O(N)$ 領域。
- `void set(int p, const T& x)` : `a[p] = x` に更新する。期待 $O(\log N)$。
- `int freq(int l, int r, const T& x) const` : 半開区間 `[l, r)` 内の `x` の個数を返す。空区間や存在しない値なら `0`。期待 $O(\log N)$。
- `typename vector<T>::const_reference get(int p) const` : 現在の `a[p]` を返す。`T` が `bool` なら値を、それ以外なら定数参照を返す。$O(1)$。
- `int size() const` : 配列長を返す。$O(1)$。

## 使い方
`T` には `int` や `long long` など、`<` で比較できる型を使う。

```cpp
PointSetRangeFrequency<long long> rf({4, 2, 4});
int count = rf.freq(0, 3, 4);
rf.set(1, 1000000000000LL);
int next = rf.freq(1, 3, 1000000000000LL);
```

頻度だけが必要ならこの構造を使える。区間内の順位・重み和も必要で、更新値を事前登録できる場合は `DynamicWeightedWaveletMatrix` を使う。値の種類が少ない場合は、頻度だけでも後者の方が速いことがある。

## 実装上の補足
`bool` 以外の整数型では、値ごとに出現位置を Treap にまとめ、ハッシュ表で各木の根を管理する。
それ以外の型では `(値, 位置)` を 1 本の `OrderStatisticTree` に保持する。どちらも更新回数によらず領域は $O(N)$。
