---
title: 無向グラフの彩色数
documentation_of: //graph/subgraph/chromatic_number.cpp
---

## 説明
単純無向グラフの彩色数を求める。30頂点以下では厳密値を求め、大きなグラフでは乱択で彩色とクリークを探して彩色数の上下界を求める。

## できること
頂点数を $n$、辺数を $m$ とする。頂点番号は $0$ から $n - 1$ とし、`edges` に各辺の両端を渡す。

- `int chromatic_number(int n, const vector<pair<int, int>> &edges)`
  彩色数を厳密に返す。辺がある30頂点のグラフでは部分集合 DP の表だけで 4 GiB を使う。時間 $O(n 2^n)$、領域 $O(2^n)$
- `ChromaticNumberBounds randomized_chromatic_bounds(int n, const vector<pair<int, int>> &edges, int trials = 16, uint64_t seed = 0)`
  最大 `trials` 回（$T \ge 1$）の乱択試行で彩色とクリークを探し、彩色数の上下界を返す。最適解が見つかる保証はない。時間 $O(T(n+m)\log n)$、領域 $O(n+m)$
  返り値は、使った色数 `color_count`（上界）、各頂点の色 `color`、見つけたクリークの頂点列 `clique`（長さが下界）を持つ。

## 使い方
```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0} };
int colors = chromatic_number(5, edges);  // 3

vector<pair<int, int>> cycle;
for (int v = 0; v < 65; ++v) cycle.emplace_back(v, (v + 1) % 65);
auto bounds = randomized_chromatic_bounds(65, cycle, 8, 554);
int lower = bounds.clique.size();  // 2
int upper = bounds.color_count;    // 3
```

## 実装上の補足
厳密版は各頂点部分集合に含まれる独立集合の個数を部分集合 DP で求め、包除原理により $k$ 個の独立集合で全頂点を覆えるかを判定する。
オーバーフローと誤判定を避けるため、積が $I(V)^k$（$I(V)$ は独立集合の総数）を超える複数の素数 mod を使う。
乱択版は、隣接頂点に使われた色の種類が最も多い頂点から塗る DSATUR を使い、同順位の頂点を乱数で選ぶ。
