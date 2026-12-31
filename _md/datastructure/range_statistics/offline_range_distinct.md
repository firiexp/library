---
title: 区間の種類数の一括計算 (静的、オフライン)
documentation_of: //datastructure/range_statistics/offline_range_distinct.cpp
---

## 説明
更新のない配列について、複数の半開区間 $[l, r)$ に現れる値の種類数をオフラインで一括計算する。オンラインで答える必要がある場合は `StaticRangeDistinct` を使う。

## できること
配列長を $N$、クエリ数を $Q$ とする。どちらも `int` に収まる範囲で使う。

- `vector<int> offline_range_distinct(const vector<T>& values, const vector<pair<int, int>>& queries)`
  各半開区間 $[l, r)$ に現れる値の種類数をクエリ順に返す。$O((N + Q)\log N)$
- `void offline_range_distinct(const vector<T>& values, int q, Read read, Write write)`
  `read()` で半開区間 `[l, r)` を `q` 個受け取り、同じ順に `write(count)` へ種類数を渡す。`read` と `write` にかかる時間を除いて $O((N + Q)\log N)$

## 使い方
`T` は `<` で比較できる型とし、区間は 0 始まりで $0 \le l \le r \le N$ とする。

```cpp
vector<int> a = {4, 7, 4, 9};
vector<pair<int, int>> queries = { {0, 4}, {1, 3}, {2, 2} };
auto ans = offline_range_distinct(a, queries);  // {3, 2, 0}
```

入出力を関数で渡す場合、`read()` は `pair<int, int>` を返す。すべての区間を読み終える前に `write` を呼ぶことがある。クエリが多いときは分割して処理するため、作業領域は $O(N)$ で済む。

```cpp
int i = 0;
auto read = [&]() { return queries[i++]; };
vector<int> result;
offline_range_distinct(a, 3, read, [&](int x) { result.push_back(x); });  // result = {3, 2, 0}
```

## 実装上の補足
ある値の出現位置を昇順に並べ、隣り合う位置の差を出現間隔とする。どの値についても出現間隔が区間の長さ以上なら、区間内の値はすべて異なる。最大の出現間隔を求めるときは、各値が位置 $-1$ と $N$ にもあるとみなす。この最大値以上の長さなら、区間にすべての種類が現れる。

最大の出現間隔が $64$ 以下なら、右端ごとに直前の最大 $64$ 要素を調べる。右端より前で同じ値が再び現れた位置をビット列に記録する。それ以外では、長さだけで答えが決まらないクエリを右端の昇順に処理する。直前の出現位置に印を付け、区間の長さから印の個数を引く。印の個数はビット列と BIT で管理する。
