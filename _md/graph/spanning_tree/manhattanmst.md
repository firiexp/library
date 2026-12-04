---
title: マンハッタンMST(Manhattan MST)
documentation_of: //graph/spanning_tree/manhattanmst.cpp
---

## 説明
平面上の点をマンハッタン距離で結ぶ最小全域木の候補辺を列挙する。

## できること
`xs` と `ys` は長さ $N$ の座標列とする。

- `vector<pair<int, int>> manhattan_mst(const vector<T> &xs, const vector<T> &ys)`
  点 `(xs[i], ys[i])` を頂点 `i` とし、候補辺の両端を頂点番号の組で返す。候補は $O(N)$ 本で、重複することがある。$O(N\log N)$

## 使い方
$x_i \pm y_i$ がオーバーフローしない型 `T` を選ぶ（$|x_i|, |y_i| \le 10^9$ なら `long long`）。候補辺の重み $|x_u-x_v|+|y_u-y_v|$ は呼び出し側で計算する。

```cpp
vector<long long> xs{0, 3, 0}, ys{0, 0, 2};
vector<KruskalEdge<long long>> edges;
for (auto [u, v] : manhattan_mst(xs, ys)) {
    long long w = abs(xs[u] - xs[v]) + abs(ys[u] - ys[v]);
    edges.emplace_back(u, v, w);
}
long long cost = kruskal(3, edges).cost;  // 5
```
