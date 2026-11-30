---
title: 直線の追加と最小値・最大値クエリ（動的 CHT）
documentation_of: //datastructure/cht/dynamic_cht.cpp
---

## 説明
直線を追加しながら、指定した座標での最小値または最大値を求める。傾きもクエリの座標も任意の順序でよく、座標の範囲を事前に決める必要はない。

## できること
これまでに追加した直線の本数を $N$ とする。使用領域は $O(N)$。

- `DynamicCHT<T, get_max> cht`
  空の集合を作る。既定の `get_max = false` では最小値、`true` では最大値を求める。$O(1)$
- `void add_line(T a, T b)`
  直線 $y = ax + b$ を追加する。償却 $O(\log N)$、最悪 $O(N)$
- `T query(T x) const`
  直線を 1 本以上追加した後に使う。座標 $x$ での最小値または最大値を返す。最悪 $O(\log N)$

## 使い方
`T` には 64 ビット以下の符号付き整数型か浮動小数点型を使う。浮動小数点数の係数と座標は有限値とする。

```cpp
DynamicCHT<long long> cht;
cht.add_line(2, 1);
cht.add_line(-1, 4);
auto y = cht.query(3);  // 1
```
