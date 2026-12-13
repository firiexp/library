---
title: 最長増加部分列
documentation_of: //dp/lis.cpp
---

## 説明
入力列から最長増加部分列を求める。

## できること
入力列の長さを $N$、最長増加部分列の長さを $L$ とする。
いずれも `strict = false` なら非減少部分列を求める。
個数を数える型 `U` には `long long` や modint を指定する。

- `int lis_length(a, strict = true)` : 狭義単調増加な最長部分列の長さを返す。時間 $O(N\log N)$、追加領域 $O(L)$
- `vector<int> lis_indices(a, strict = true)` : 最長部分列の添字を昇順で返す。最適解が複数なら任意の1つを返す。時間 $O(N\log N)$、追加領域 $O(N)$
- `vector<int> lis_membership(a, strict = true)` : 各要素が最長部分列に含まれるかを配列で返す。どれにも含まれなければ `0`、一部に含まれれば `1`、すべてに含まれれば `2`。時間 $O(N\log N)$、追加領域 $O(N)$
- `pair<int, U> lis_count<U>(a, strict = true)` : 最長部分列の長さと個数を返す。元の添字列が異なれば別に数える。時間 $O(N\log N)$、追加領域 $O(N)$

## 使い方
要素の大小比較には `<` を使う。

```cpp
vector<int> a = {1, 3, 2, 4, 0};
int len = lis_length(a);             // 3
auto idx = lis_indices(a);           // 例: {0, 2, 3}
auto mem = lis_membership(a);        // {2, 1, 1, 2, 0}
auto [l, cnt] = lis_count<mint>(a);  // {3, 2}
```

## 実装上の補足
空配列に対して `lis_count` は `{0, 1}` を返す。
`lis_count` は座標圧縮した値の上で、(長さ, 個数) の集約を BIT で管理する。
