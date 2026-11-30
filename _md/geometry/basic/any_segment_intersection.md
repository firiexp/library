---
title: 整数線分の交差ペア探索
documentation_of: //geometry/basic/any_segment_intersection.cpp
---

## 説明
整数座標の線分から、共有点を持つ2本を探す。各線分は両端点を含み、両端点が等しい線分は点として扱う。

## できること
$N$ を線分の本数とし、各端点の座標は $|x|, |y| \le 10^{18}$ とする。

- `pair<int, int> any_segment_intersection(vector<pair<IntPoint, IntPoint>> segments)`
  交わる2本の添字（0始まり）を返す。交わる組がなければ `{-1, -1}` を返す。最悪 $O(N \log N)$ 時間、追加領域 $O(N)$

## 使い方
```cpp
vector<pair<IntPoint, IntPoint>> segments{
    { {0, 0}, {6, 6} }, { {0, 6}, {6, 0} }, { {0, 9}, {6, 9} }
};
auto [i, j] = any_segment_intersection(segments);  // i と j は 0 と 1（順不同）
```
