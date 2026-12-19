---
title: 区間の種類数の一括計算 (静的、オフライン)
documentation_of: //datastructure/range_statistics/offline_range_distinct.cpp
---

## 説明
更新のない配列について、複数の半開区間 $[l, r)$ に現れる値の種類数をオフラインで一括計算する。オンラインで答える必要がある場合は `StaticRangeDistinct` を使う。

## できること
配列長を $N$、クエリ数を $Q$ とする。

- `vector<int> offline_range_distinct(const vector<T>& values, const vector<pair<int, int>>& queries)`
  各半開区間 $[l, r)$ に現れる値の種類数をクエリ順に返す。$O((N + Q)\log N)$
- `void offline_range_distinct(const vector<T>& values, int q, Read read, Write write)`
  `read()` で半開区間 `[l, r)` を `q` 個受け取り、同じ順に `write(count)` へ種類数を渡す。`read`・`write` の処理時間を除き時間 $O((N + Q)\log N)$、追加領域 $O(N)$

## 使い方
`T` は `<` で比較できる型とし、区間は 0 始まりで $0 \le l \le r \le N$ とする。

```cpp
vector<int> a = {4, 7, 4, 9};
vector<pair<int, int>> queries = { {0, 4}, {1, 3}, {2, 2} };
auto ans = offline_range_distinct(a, queries);  // {3, 2, 0}
```

入出力を関数で渡す場合、`read()` は `pair<int, int>` を返す。すべての区間を読み終える前に `write` が呼ばれることがある。

```cpp
int i = 0;
auto read = [&]() { return queries[i++]; };
vector<int> result;
offline_range_distinct(a, 3, read, [&](int x) { result.push_back(x); });  // result = {3, 2, 0}
```

## 実装上の補足
クエリを右端昇順に走査し、各値の直前出現位置を BIT とビット列で管理して種類数を求める。
大量のクエリでは一定件数ごとに分割処理するため、追加領域は $O(N)$ に収まる。
