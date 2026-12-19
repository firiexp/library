---
title: 凸包(Convex Hull)
documentation_of: //geometry/convex/convex_hull.cpp
---

## 説明
整数座標の点集合の凸包と、凸包に対する点の包含判定を扱う。

## できること
入力点数を $N$、凸包の頂点数を $H$ とする。座標は 64 ビット整数とする。

- `vector<IntPoint> convex_hull<keep_collinear = false>(vector<IntPoint> ps)`
  凸包を辞書順最小点から反時計回りに返す。`keep_collinear = true` なら辺上の入力点も残す。重複座標は一度だけ返す。$O(N)$
- `vector<int> convex_hull_indices<keep_collinear = false>(const vector<IntPoint>& points)`
  同じ凸包を元の入力添字（0 始まり）で返す。重複座標は最小の添字を選ぶ。$O(N)$
- `int contains_convex(const vector<IntPoint>& hull, IntPoint p)`
  `p` が凸包の外側なら `0`（OUT）、境界上なら `1`（ON）、内部なら `2`（IN）を返す。$O(\log H)$

## 使い方
点列を `vector<IntPoint>` で渡し、各座標は $|x|, |y| \le 10^{18}$ とする。
`contains_convex` には `convex_hull(points)` が返す、反時計回りで重複・辺上の中間点を含まない凸包を渡す（`keep_collinear = true` の結果は渡さない）。
凸包が 0 点なら常に `0`、1 点なら同一点だけ `1`、2 点なら閉線分上だけ `1` を返す。

```cpp
auto hull = convex_hull(points);
int location = contains_convex(hull, IntPoint(3, 4));
auto boundary = convex_hull<true>(points);
```

## 例
頂点に重みなどの付随情報がある場合は、`convex_hull_indices` で元の添字を受け取れる。

```cpp
vector<IntPoint> points{ {1, 1}, {0, 0}, {1, 0}, {0, 0} };
vector<int> weights{10, 20, 30, 40};
auto ids = convex_hull_indices(points);
for (int id : ids) {
    auto point = points[id];
    int weight = weights[id];
}
```

この例では `ids` は `{1, 2, 0}` となり、同じ座標を持つ添字 3 は選ばれない。

## 実装上の補足
座標の辞書順ソートには上位ビット基準のバケットソートを用い、Andrew's monotone chain で凸包を構築する。外積は `__int128` で計算する。
重複を除いて 2 点以下なら辞書順のまま返し、全点共線なら既定で両端の 2 点、`keep_collinear = true` で相異なる全点を辞書順に返す。
包含判定は先頭点からの扇形を二分探索し、整数演算だけで分類する。
