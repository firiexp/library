---
title: 非負整数の順序集合
documentation_of: //datastructure/ordered_set/radix_ordered_set.cpp
---

## 説明
非負整数の集合を管理し、値の順位や指定した順位の値を求める。追加する値をあらかじめ列挙する必要はない。

## できること
`int` は 32 ビットとする。初期列の長さと集合の要素数 $N$ は `int` に収まること。使用領域は $O(N)$。

- `RadixOrderedSet()`
  空の集合を作る。$O(1)$
- `RadixOrderedSet(const vector<int>& a)`
  非負整数の列 `a` から重複を除いて集合を作る。$O(|a|)$
- `int size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  空なら `true`、そうでなければ `false` を返す。$O(1)$
- `bool insert(int x)`
  `x`（$x \ge 0$）を追加する。すでに含まれていれば `false`、新しく追加されれば `true` を返す。$O(1)$
- `bool erase(int x)`
  `x` を削除する。含まれていなければ `false`、削除されれば `true` を返す。$O(1)$
- `bool contains(int x) const`
  `x` を含むなら `true`、含まなければ `false` を返す。$O(1)$
- `int order_of_key(int x) const`
  `x` 未満の要素数を返す。$O(1)$
- `int find_by_order(int k) const`
  小さい順に 0 始まりで `k` 番目の値を返す。範囲外なら `-1`。$O(1)$
- `int prev(int x) const`
  `x` 以下の最大値を返す。なければ `-1`。$O(1)$
- `int next(int x) const`
  `x` 以上の最小値を返す。なければ `-1`。$O(1)$

## 使い方
初期値が昇順に並んで重複もなければ、列をコンストラクタに渡すと一括で構築できる。

```cpp
RadixOrderedSet s({7, 2, 7});
s.insert(5);        // true
s.order_of_key(7);  // 2
s.find_by_order(1); // 5
s.prev(5);          // 5
s.erase(5);         // true
s.next(5);          // 7
s.next(8);          // -1
```

## 実装上の補足
32 分岐の圧縮基数木を使う。内部節点では子ごとの要素数が変わったときに、次の検索まで累積和の再計算を遅らせる。
葉では値を昇順に並べ、値域が狭いときはビット集合も使って順位を求める。
