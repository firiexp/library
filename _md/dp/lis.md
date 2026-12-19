---
title: 最長増加部分列
documentation_of: //dp/lis.cpp
---

## 説明
配列の最長増加部分列について、長さ・復元・所属判定・個数を扱う。

## できること
入力列の長さを $N$ とする。いずれも `strict = false` とすると広義単調増加（非減少）部分列を求める。

- `int lis_length(const vector<T>& a, bool strict = true)` : 最長部分列の長さを返す。$O(N \log N)$
- `vector<int> lis_indices(const vector<T>& a, bool strict = true)` : 最長部分列の添字を昇順で返す。最適解が複数ある場合は 1 つを返す。$O(N \log N)$
- `vector<int> lis_membership(const vector<T>& a, bool strict = true)` : 各要素が最長部分列に含まれるかを配列で返す。どれにも含まれなければ `0`、一部に含まれれば `1`、すべてに含まれれば `2`。$O(N \log N)$
- `pair<int, U> lis_count<U>(const vector<T>& a, bool strict = true)` : 最長部分列の長さと個数を返す。空配列では `{0, 1}`。元の添字列が異なれば別に数える。$O(N \log N)$

## 使い方
要素の比較には `<` を使う。`lis_count` の型引数 `U` には `long long` や `mint` などを指定する。

```cpp
vector<int> a = {1, 3, 2, 4, 0};
int len = lis_length(a);             // 3
auto idx = lis_indices(a);           // {0, 2, 3}
auto mem = lis_membership(a);        // {2, 1, 1, 2, 0}
auto [l, cnt] = lis_count<mint>(a);  // {3, 2}
```

## 実装上の補足
`lis_indices` と `lis_membership` は各位置で終わる最長長さを記録して右から復元・判定する。`lis_count` は座標圧縮と BIT で `(長さ, 個数)` を集約する。
