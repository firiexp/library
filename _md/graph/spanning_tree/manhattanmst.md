---
title: マンハッタンMST(Manhattan MST)
documentation_of: //graph/spanning_tree/manhattanmst.cpp
---

## 説明
平面上の点をマンハッタン距離で結ぶ最小全域木を求める。候補辺だけを列挙することもできる。

## できること
`xs` と `ys` は長さ $N$ の座標列とし、点 `(xs[i], ys[i])` を頂点 `i`（0-indexed）とする。

- `pair<Cost, vector<pair<int, int>>> manhattan_mst_tree<Cost = long long>(const vector<T> &xs, const vector<T> &ys)`
  最小全域木の重みの総和と、木を構成する辺 `(u, v)` の配列を返す。$O(N\log N)$
- `vector<pair<int, int>> manhattan_mst(const vector<T> &xs, const vector<T> &ys)`
  最小全域木を作れる候補辺 `(u, v)` を返す。候補は $O(N)$ 本で、重複することがある。$O(N\log N)$

## 使い方
座標型 `T` には $x_i \pm y_i$ がオーバーフローしない符号付き型を使う（$|x_i|, |y_i| \le 10^9$ なら `int` で足りる）。
`Cost` には座標・距離・重みの総和を表せる符号付き型を指定し、省略時は `long long` になる。浮動小数点数の座標では `manhattan_mst_tree<double>(xs, ys)` のように明示する。

```cpp
vector<int> xs{0, 3, 0}, ys{0, 0, 2};
auto [cost, tree] = manhattan_mst_tree(xs, ys);  // cost == 5, tree.size() == 2
```

## 実装上の補足
4 方向の平面走査で候補辺を列挙し、Kruskal 法で最小全域木を構築する。
