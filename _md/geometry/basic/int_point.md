---
title: 整数座標点
documentation_of: //geometry/basic/int_point.cpp
---

## 説明
整数座標を持つ平面上の点を表す。

## できること
- `IntPoint(x, y)`：`long long` の座標 `x`, `y` を持つ点を作る。引数なしなら原点。$O(1)$
- `p.x`, `p.y`：各座標を読み書きする。$O(1)$
- `p < q`：$x$ 座標、次に $y$ 座標の辞書順で比較する。$O(1)$
- `p == q`, `p != q`：座標の一致・不一致を返す。$O(1)$
- `p + q`, `p - q`, `p += q`, `p -= q`：座標ごとに加減算する。$O(1)$
- `-p`：両座標の符号を反転した点を返す。$O(1)$
- `long long cross_ll(IntPoint a, IntPoint b, IntPoint c)`：ベクトル $b-a$ と $c-a$ の外積を返す。差、積、外積が `long long` に収まる範囲で使う。$O(1)$
- `__int128 cross_i128(IntPoint a, IntPoint b, IntPoint c)`：同じ外積を `__int128` で計算して返す。各座標の絶対値が $10^{18}$ 以下なら使える。$O(1)$

## 使い方
`cross_i128` はコンパイラが `__SIZEOF_INT128__` を定義する環境で使える。
凸包、最近点対、最遠点対、ミンコフスキー和を求めるときは `vector<IntPoint>` を渡す。座標の範囲は各アルゴリズムの説明に従う。

```cpp
IntPoint a{0, 0}, b{3, 0}, c{0, 4};
IntPoint sum = b + c;
auto [x, y] = sum;  // x = 3, y = 4
long long area2 = cross_ll(a, b, c);  // 12
```

実数座標系との使い分けは[幾何ライブラリの選び方（実数系 vs 整数系）](../../guides/geometry_guide.html)を参照。
