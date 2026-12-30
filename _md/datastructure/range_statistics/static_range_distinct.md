---
title: 静的区間の種類数
documentation_of: //datastructure/range_statistics/static_range_distinct.cpp
---

## 説明
更新のない配列について、指定した区間に含まれる値の種類数を求める。

## できること
配列長を $N$ とする。$N$ は `int` に収まる必要がある。

- `StaticRangeDistinct<T> distinct(const vector<T>& values)`
  配列から構築する。時間 $O(N\log N)$、領域 $O(N)$
- `int count(int l, int r) const`
  半開区間 `[l, r)` に含まれる値の種類数を返す。$O(\log N)$

## 使い方
`T` には `<` で比較できる型を使う。添字は $0$ 始まりで、$0 \le l \le r \le N$ とする。

```cpp
vector<long long> values = {1, 2, 1, 3};
StaticRangeDistinct<long long> distinct(values);
int kinds = distinct.count(1, 4);  // 3
```

他の2次元クエリ・区間統計との使い分けは[2次元クエリ・区間統計の選び方](../../guides/range_2d_and_statistics_guide.html)を参照。

## 実装上の補足
位置 $i$ と、同じ値が直前に現れた位置 $p$ を組にする。区間 $[l,r)$ の長さから、$l \le p < i < r$ を満たす組の数を引くと種類数が分かる。

組を $i$ の昇順に並べ、$p$ を昇順の順位に置き換える。各位置は高々一度しか $p$ にならないので、順位の列は順列になる。この順列を上位から $2$ ビットずつに分けて管理し、$i < r$ を満たす先頭部分で $p \ge l$ となる個数を数える。

全要素が相異なる場合と全要素が等しい場合は、各クエリに $O(1)$ で答える。
