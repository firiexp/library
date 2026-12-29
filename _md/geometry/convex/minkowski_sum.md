---
title: 整数凸多角形のミンコフスキー和
documentation_of: //geometry/convex/minkowski_sum.cpp
---

## 説明
整数凸多角形 $A, B$ のミンコフスキー和 $A+B = \{a+b \mid a \in A, b \in B\}$ を求める。

## できること
- `vector<IntPoint> minkowski_sum(const vector<IntPoint>& a, const vector<IntPoint>& b)`
  和の凸包の頂点を辞書順最小の点から反時計回りに返す。重複点と辺上の中間点は除く。どちらかが空なら空配列を返す。最悪 $O(|A|+|B|)$ 時間、返却領域 $O(|A|+|B|)$、出力を除く追加領域 $O(1)$

## 使い方
各凸包の頂点を反時計回りに並べて渡す。始点は任意で、重複点、辺上の中間点、末尾の閉点は含めない。
1 点は点、2 点は線分として扱う。`convex_hull` の結果をそのまま使える。
入力座標は $|x|, |y| \le 10^{18}$ とする。出力座標の絶対値は $2\times10^{18}$ 以下になる。

```cpp
vector<IntPoint> a{ {2, 0}, {0, 0} };
vector<IntPoint> b{ {0, 0}, {0, 1} };
auto sum = minkowski_sum(a, b);  // {(0, 0), (2, 0), (2, 1), (0, 1)}
```

## 実装上の補足
各凸包を辞書順の最小点と最大点で上下に分け、辺を偏角順に併合する。同じ向きの平行辺はまとめる。
`__int128` が使えない環境では積を上位と下位に分けて比較し、外積の符号を求める。
