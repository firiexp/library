---
title: 3次元幾何
documentation_of: //geometry/basic/geometry3d.cpp
---

## 説明
3次元ベクトルの演算、平面の構築、直線と平面の交点を扱う。

## できること
各操作は $O(1)$。

- `Point3(x = 0, y = 0, z = 0)`
  座標 $(x,y,z)$ の点・ベクトルを作る
- `in >> p`
  入力ストリームから `Point3` の座標を `x`, `y`, `z` の順に読み込む
- `a + b`, `a - b`, `a * k`, `a / k`
  ベクトル演算をする
- `Real3 dot(Point3 a, Point3 b)`
  内積を返す
- `Real3 norm(Point3 a)`
  二乗ノルムを返す
- `Real3 abs(Point3 a)`
  ノルムを返す
- `Point3 cross(Point3 a, Point3 b)`
  外積を返す
- `Plane()`
  法線が $(0,0,1)$ の平面 $z=0$ を作る
- `Plane(a, b, c, d)`
  平面 $ax + by + cz + d = 0$ を作る。$(a,b,c)$ は平面の法線
- `Plane(p, q, r)`
  3 点を通る平面を作る。3 点が同一直線上なら法線が 0 になる
- `Real3 p.eval(const Point3& x) const`
  点 `x` を平面式に代入した値を返す。平面上で 0、法線側で正、反対側で負
- `Point3 crossPoint(Point3 s, Point3 t, Plane p)`
  2点 `s`, `t` を通る直線と平面 `p` の交点を返す。平行なときは使えない

## 使い方
`Point3` をベクトルとして扱い、`Plane` は係数指定か 3 点指定で作る。
直線と平面の交点は `crossPoint` を使う。

```cpp
Point3 a(0, 0, 0), b(1, 0, 0), c(0, 1, 0);
Plane p(a, b, c);
Point3 s(0, 0, 1), t(0, 0, -1);
Point3 x = crossPoint(s, t, p);
```

## 実装上の補足
`Real3` は `double` で、許容誤差として `EPS3` を置いている。
`crossPoint` は分母が 0 に近いと不安定なので、必要なら `abs(den) < EPS3` 相当の判定を呼び出し側で入れる。
