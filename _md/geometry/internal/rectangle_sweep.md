---
title: 長方形の走査線処理
documentation_of: //geometry/internal/rectangle_sweep.cpp
---

## 説明
`AreaOfUnionOfRectangles` と `PerimeterOfUnionOfRectangles` が使う内部部品。
長方形の上下端の座標を圧縮し、左右の辺を走査する順に並べる。区間木では被覆状態の変化を祖先に伝える。

## 実装上の補足
整数座標と整数の集計型を使い、両軸の座標幅がそれぞれ符号なし32ビットに収まる場合は、大きな入力に基数ソートを使う。
このとき、すでに走査した長方形で全体が覆われていると分かった長方形は、左右両方の辺を処理対象から外す。
