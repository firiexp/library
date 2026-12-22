---
title: 無向グラフの彩色数
documentation_of: //graph/subgraph/chromatic_number.cpp
---

## 説明
単純無向グラフの彩色数を求める。30頂点以下では厳密値を求め、大きなグラフでは乱択で彩色とクリークを探して彩色数の上下界を求める。

## できること
頂点数を $n$、辺数を $m$ とする。頂点番号は $0$ から $n - 1$ とし、`edges` に各辺の両端を渡す。

- `int chromatic_number(int n, const vector<pair<int, int>> &edges)`
  $0 \le n \le 30$ で彩色数を厳密に返す。頂点がなければ $0$ を返す。
  最悪時間 $O(m+n 2^n)$、追加領域 $O(2^{4n/5})$。探索だけで求まるときの追加領域は $O(n)$。
  30頂点で部分集合 DP に切り替えた場合、`int` が32ビットなら作業配列に約 43 MiB を使う。
- `ChromaticNumberBounds randomized_chromatic_bounds(int n, const vector<pair<int, int>> &edges, int trials = 16, uint64_t seed = 0)`
  彩色とクリークを探して彩色数の上下界を返す。最適解が見つかる保証はない。
  $2m$ が `int` に収まるときに使う。試行回数の上限を $T$（`trials`、$T \ge 1$）とすると、時間 $O(T(n+m)\log n)$、追加領域 $O(n+m)$。
  返り値は使った色数 `color_count`（上界）、各頂点の色 `color`、見つけたクリークの頂点列 `clique`（長さが下界）を持つ。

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
隣接頂点に使われた色の種類が最も多い頂点から塗る DSATUR を使う。
厳密版は分枝限定法で探索し、探索回数の上限を超えたら頂点集合を二分した部分集合 DP と包除原理に切り替える。
乱択版は二分ヒープで優先順位を管理し、同順位の頂点を乱数で選ぶ。
