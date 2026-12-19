---
title: 非負整数の順序集合
documentation_of: //datastructure/ordered_set/radix_ordered_set.cpp
---

## 説明
非負の `int` を重複なく管理し、追加・削除・順位取得・$k$ 番目取得・前後検索をオンラインで処理する。値の事前列挙や座標圧縮は不要。

## できること
`int` は 32 ビットとし、要素数を $N$ とする。使用領域は $O(N)$。

- `RadixOrderedSet()`
  空の集合を作る。$O(1)$
- `RadixOrderedSet(const vector<int>& a)`
  非負整数の列 `a` の値を重複を除いて登録する。$O(|a|)$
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
コンストラクタや `insert` に渡す値は 0 以上とする。

```cpp
RadixOrderedSet s({7, 2, 7});
s.insert(5);
s.order_of_key(7);  // 2
s.find_by_order(1); // 5
s.prev(5);          // 5
s.erase(5);
s.next(5);          // 7
s.next(8);          // -1
```

## 実装上の補足
32 分岐の圧縮基数木（radix tree）で実装しており、32 ビット非負整数では深さが定数に収まる。
内部節点に子ごとの要素数を持つため、値域全体を確保せずにオンラインで順序統計クエリを処理できる。
