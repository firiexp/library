---
title: 整数点集合の凸包層分解
documentation_of: //geometry/convex/convex_layers.cpp
---

## 説明
整数点集合の凸包の境界にある点をすべて取り除き、残った点で同じ操作を繰り返す。
辺の途中にある点もその層に含める。凸包が線分または1点になったら、残った点すべてを最後の層とする。

## できること
入力点数を $N$ とし、各点の座標は $|x|, |y| \le 10^{18}$ とする。

- `vector<int> convex_layers(const vector<IntPoint>& points)`
  各点の層番号を入力順に返す。最も外側の層を1とし、同じ座標の点には同じ番号を付ける。$O(N\log^2 N)$ 時間・$O(N)$ 追加領域

## 使い方
```cpp
vector<IntPoint> points{ {1, 1}, {0, 0}, {4, 0}, {2, 0}, {0, 4} };
auto layers = convex_layers(points);  // {2, 1, 1, 1, 1}
```
