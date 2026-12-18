---
title: CHT (傾きを任意の順に追加する、動的) 
documentation_of: //datastructure/cht/dynamic_cht.cpp
---

## 説明
直線を追加しながら、指定した座標での最適値を求める。傾きも座標も任意の順でよい。
`get_max = false` (既定値) で最小値を求める。`true` なら最大値を求める。

## できること
追加した直線の本数を $N$ とする。使用領域は $O(N)$。

- `DynamicCHT<T, get_max> cht`
  空の集合を作る。$O(1)$
- `int add_line(T a, T b, int id = -1)`
  直線 $y=ax+b$ を追加し、ID を返す。償却 $O(\log N)$、最悪 $O(N)$
- `T query(T x) const`
  $x$ での最適値を返す。直線がなければ `INF<T>`（最大値版は `-INF<T>`）を返す。$O(\log N)$
- `pair<T, int> query_with_id(T x) const`
  `query(x)` の返り値と直線の ID を組にして返す。同値なら最適な直線のうち 1 本を選ぶ。直線がなければ ID は `-1`。$O(\log N)$

## 使い方
`id` を省略すると、追加順に 0 始まりの通し番号を割り当てる（`id` を指定した追加も数える）。
`T` には 64 ビット以下の符号付き整数型か浮動小数点型を使う。

```cpp
DynamicCHT<long long> cht;
cht.add_line(2, 1);
cht.add_line(-1, 4);
auto y = cht.query(3);  // 1
```
