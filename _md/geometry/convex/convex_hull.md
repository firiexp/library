---
title: 凸包(Convex Hull)
documentation_of: //geometry/convex/convex_hull.cpp
---

## 説明
整数座標の点集合から凸包を求め、指定した点が凸包のどこにあるかを判定する。

## できること
入力点数を $N$、凸包の頂点数を $H$ とする。
凸包は $x$ 座標、次に $y$ 座標を比べて辞書順で最小の点から反時計回りに並べる。
同じ座標の点は 1 つだけ残す。

- `vector<IntPoint> convex_hull<keep_collinear = false>(const vector<IntPoint>& points)`
  凸包の頂点列を返す。`keep_collinear = true` なら辺上の中間点も残す。$O(N)$
- `vector<int> convex_hull_indices<keep_collinear = false>(const vector<IntPoint>& points)`
  同じ凸包を入力中の添字（0 始まり）で返す。座標が同じなら最小の添字を選ぶ。$O(N)$
- `int contains_convex(const vector<IntPoint>& hull, IntPoint p)`
  `p` が凸包の外側なら `0`（OUT）、境界上なら `1`（ON）、内部なら `2`（IN）を返す。$O(\log H)$

重複を除いて 2 点以下なら辞書順のまま返す。
相異なる 3 点以上がすべて一直線上にある場合は両端の 2 点だけを返し、`keep_collinear = true` なら全点を辞書順に返す。

## 使い方
点列を `vector<IntPoint>` で渡す。座標には 64 ビット整数を使い、 $|x|, |y| \le 10^{18}$ とする。
`contains_convex` には `convex_hull(points)` の結果を渡す。辺上の中間点を含む列は使えない。
凸包が空なら常に `0`、1 点なら同一点だけ `1`、2 点なら閉線分上だけ `1` を返す。

```cpp
vector<IntPoint> points{ {0, 0}, {2, 0}, {4, 0}, {0, 4} };
auto hull = convex_hull(points);  // {(0, 0), (4, 0), (0, 4)}
int location = contains_convex(hull, {1, 1});  // 2
auto boundary = convex_hull<true>(points);  // {(0, 0), (2, 0), (4, 0), (0, 4)}
```

## 例
頂点の重みを取り出すには `convex_hull_indices` で元の添字を求める。

```cpp
vector<IntPoint> points{ {1, 1}, {0, 0}, {1, 0}, {0, 0} };
vector<int> weights{10, 20, 30, 40};
auto ids = convex_hull_indices(points);  // {1, 2, 0}
int weight = weights[ids[0]];  // 20
```

## 実装上の補足
点が多いときは $x$ 座標の範囲を分割し、左右の区間にある点の $y$ 座標から凸包に残らない点を除く。
辞書順の両端を結ぶ直線で候補を上下に分け、上位ビットから順にバケットソートし、Andrew の単調鎖法で凸包を構築する。
点が少ないときは QuickHull も使う。
包含判定では先頭点からの扇形を二分探索する。
`__int128` が使えない環境では積を上位と下位に分けて比較し、外積の符号を求める。
