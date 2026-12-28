---
title: 幾何ライブラリ(Geometry)
documentation_of: //geometry/basic/geometry.cpp
---

## 説明
`double` 型の2次元座標で、交点や距離、多角形の面積を求める。許容誤差 `EPS` は $10^{-10}$。

## できること
多角形・点列の頂点数を $N$ とする。

### 基本型・ベクトル演算
- `Point(x, y)`
  座標 $(x,y)$ の点を作る。引数が1つなら $y=0$、引数なしなら原点。加減、スカラー乗除、`<`（`x` 優先、同値なら `y`）、`>>` 入力を持つ。$O(1)$
- `Segment(a, b)`
  端点が `a`, `b` の線分を作る。引数なしなら両端点は原点。$O(1)$
- `Line(a, b)`
  `a` から `b` に向かう直線を作る。引数なしなら原点から $(1,0)$ に向かう $x$ 軸。$O(1)$
- `Circle(c, r)`
  中心 `c`、半径 `r` の円を作る。引数なしなら中心は原点、半径は $0$。$O(1)$
- `Polygon`
  多角形の頂点列を表す `vector<Point>` の別名
- `dot(a, b)` / `cross(a, b)` / `abs(a)` / `arg(p)` / `polar(r, t)`
  内積、外積、ノルム、偏角、極座標からの点生成。各 $O(1)$
- `angle(a, b)`
  非零ベクトルのなす角をラジアンで $[0, \pi]$ に返す。内積・外積を `double` で評価できる範囲を前提とする。$O(1)$
- `int ccw(Point a, Point b, Point c)`
  `a -> b` に対する `c` の位置関係を返す（`COUNTER_CLOCKWISE = 1`、`CLOCKWISE = -1`、`ONLINE_BACK = 2`、`ONLINE_FRONT = -2`、`ON_SEGMENT = 0`）。$O(1)$

### 交差・距離・射影・接線
直線を指定するときは異なる2点を渡す。線分を軸とする射影・反射や、円周と線分の交点を求めるときも、両端点は異なるものとする。

- `bool intersect(Segment s, Segment t)` / `bool intersect(Segment s, Line t)`
  線分同士、または線分と直線が交差するかを返す。線分同士の判定で一方が1点なら、その点ともう一方の線分との距離が `EPS` 以下のときに交差とする。$O(1)$
- `int intersect(Circle c1, Circle c2)`
  2円の共通接線の本数に対応する位置関係を返す（`CONTAIN = 0`、`INSCRIBE = 1`、`INTERSECT = 2`、`CIRCUMSCRIBED = 3`、`SEPARATE = 4`）。$O(1)$
- `double distance(Line l, Point c)` / `distance(Segment s, Point c)` / `distance(Segment s, Segment t)`
  直線・線分と点、または線分同士の距離を返す。$O(1)$
- `Point project(Line l, Point p)`
  点 `p` から直線 `l` に下ろした垂線の足を返す。$O(1)$
- `Point project(Segment s, Point p)`
  点 `p` から両端点 `s.a`、`s.b` を通る直線に下ろした垂線の足を返す。足が線分の外にある場合もその点を返す。$O(1)$
- `Point reflect(Line l, Point p)`
  直線 `l` を軸に、点 `p` を反射した点を返す。$O(1)$
- `Point reflect(Segment s, Point p)`
  線分 `s` の両端点を通る直線を軸に、点 `p` を反射した点を返す。$O(1)$
- `bool is_orthogonal(Segment s, Segment t)` / `bool is_parallel(Segment s, Segment t)`
  直交判定・平行判定を返す。$O(1)$
- `Point crossPoint(Segment s, Segment t)`
  交差する2線分の交点を返す。線分が重なる場合は、共通部分の端点を1つ返す。$O(1)$
- `Point crossPoint(Line s, Line t)`
  2直線が1点で交わればその点、一致すれば `t.a` を返す。異なる平行線には使えない。$O(1)$
- `Polygon crossPoint(Circle c, Line l)`
  円周と直線の交点を `l.a` から `l.b` に向かう順に返す。接するときは1点、交点がなければ空。$O(1)$
- `Polygon crossPoint(Circle c, Segment s)`
  円周と線分の交点を `s.a` から `s.b` に向かう順に返す。$O(1)$
- `Polygon crossPoint(Circle c1, Circle c2)`
  2円が交わるときは2つの交点、内接・外接するときは1つの接点を返す。交点がない場合と、半径が正の2円が一致する場合は空。$O(1)$
- `Polygon tangent(Circle c, Point p)`
  半径が正の円に点 `p` から引ける接線の接点を返す。`p` が円の外部なら2点、円周上なら `{p}`、内部なら空。$O(1)$
- `vector<Line> tangent(Circle c1, Circle c2)`
  2円の共通接線を返す。両方の半径が正なら、各直線の `a` は大きい方の円（半径が等しければ `c1`）の接点で、`b` はもう一方の円の接点。2つの接点が重なるときは、`b` に接線上の別の点を返す。$O(1)$

### 多角形・点集合
- `double area(const Polygon& v)`
  多角形の符号付き面積を返す。$O(N)$
- `double area(Circle c, const Polygon& v)`
  円 `c` と多角形 `v` の共通部分の符号付き面積を返す。頂点順が反時計回りなら正、時計回りなら負とする。$O(N)$
- `double area(Circle a, Circle b)`
  2円の共通部分の面積を返す。内接なら小さい方の円の面積、外接なら $0$ を返す。$O(1)$
- `bool is_convex(const Polygon& v)`
  反時計回りの多角形が凸かを返す。$O(N)$
- `int contains(const Polygon& v, Point p)`
  点 `p` が多角形 `v` の内部なら `2`、辺上なら `1`、外部なら `0` を返す。$O(N)$
- `int contains_convex(const Polygon& v, Point p)`
  凸多角形 `v` に対する点 `p` の位置を判定する。頂点順は時計回り・反時計回りのどちらでもよく、辺上の中間点も含められる。返り値は `contains` と同じ。通常 $O(\log N)$、全頂点が共線の場合などは $O(N)$
- `Polygon convex_hull(Polygon v)`
  重複のない点列 `v` の凸包を返す。$y$ が最小の点（同値なら $x$ が最小の点）から反時計回りに並べ、辺上の入力点も残す。全点が共線なら、その始点から反対側の端点まで各点を順に1回ずつ返す。$O(N\log N)$
- `double diameter(const Polygon& v)`
  反時計回りの凸多角形の直径を返す。同じ頂点が連続してもよい。空・1点では `0`、全点が共線の場合は両端の距離を返す。座標差と外積、距離の二乗は有限の `double` に収まるものとする。時間 $O(N)$、追加領域 $O(1)$
- `Polygon convexCut(const Polygon& v, Line l)`
  反時計回りの凸多角形を有向直線 `l` で切り、左側に残る部分の頂点列を返す。切断線上の頂点は1回ずつ残す。$O(N)$
- `double closest_pair(Polygon& v, int l = 0, int r = -1)`
  指定区間の最近点間距離を返す。重複点があれば `0`。$l \ge 0$ とし、区間には2点以上含める。
  `r == -1` なら全体を $x$ 座標順に並べてから `[l, v.size())` を調べる。時間 $O(N\log N)$、追加領域 $O(N)$
  それ以外では $r \le N$ とし、`[l, r)` を `Point::operator<` 順に並べておく。$K=r-l$ として時間 $O(K\log K)$、追加領域 $O(K)$
  座標差とその二乗、距離の二乗が有限の `double` に収まることを前提とする。

## 使い方
```cpp
Line axis({0, 0}, {1, 1});
Point p = reflect(axis, {2, 3});  // (3, 2)
```

`closest_pair(v)` の呼び出し後は全体が $y$ 座標順になる。
`r >= 0` で `closest_pair(v, l, r)` を呼ぶと、区間内だけを $y$ 座標順に並べ替え、区間外は読み書きしない。
整数座標系との使い分けは[幾何ライブラリの選び方（実数系 vs 整数系）](../../guides/geometry_guide.html)を参照。

## 実装上の補足
`Point`、`Line`、`Polygon` などの基本型は内部部品 `real_plane.cpp` にまとめている。
`diameter` と `closest_pair` は距離の二乗を比較し、最後に距離を返すときだけ平方根を取る。
`diameter` は各座標の最小値と最大値から軸平行な外接長方形を求める。多角形の 2 頂点を結ぶ線分がこの長方形の対角線なら、その長さが直径となる。それ以外は回転キャリパー法で求める。
`closest_pair` では入力と作業配列を交互に $y$ 座標順のマージ先にする。マージ元は境界付近の候補列に再利用する。距離の比較に `EPS` は加えない。
