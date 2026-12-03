---
title: 二部グラフの最小辺彩色
documentation_of: //graph/matching/bipartite_edge_coloring.cpp
---

## 説明
二部グラフの辺を最小色数で塗り分ける。同じ頂点に接する辺には異なる色を割り当てる。

## できること
左右の頂点数を $L, R$、辺数を $M$ とする。

- `pair<int, vector<int>> bipartite_edge_coloring(int l, int r, const vector<pair<int, int>> &edges)`
  色数と各辺の色を `{k, color}` で返す。`k` は最大次数 $\Delta$、`color[i]` は入力辺 `edges[i]` の色番号（`0` 以上 `k` 未満）。辺がなければ `{0, {}}` を返す。
  最悪時間 $O(L + R + M \log M)$。領域 $O(L + R + M)$

## 使い方
`edges` の各要素を、左側の頂点番号 $0 \le u < L$ と右側の頂点番号 $0 \le v < R$ の組とする。色ごとに辺を集めると、各色が 1 つのマッチングになる。

```cpp
vector<pair<int, int>> edges = { {0, 0}, {1, 1}, {0, 1}, {0, 1} };
auto [k, color] = bipartite_edge_coloring(2, 2, edges);  // k == 3
vector<vector<int>> matching(k);
for (int i = 0; i < int(edges.size()); ++i) matching[color[i]].push_back(i);
```

## 実装上の補足
同じ側で次数の合計が $\Delta$ 以下の頂点をまとめ、辺を補って正則二部グラフを作る。次数が偶数ならオイラー閉路に沿って辺を二分し、奇数なら重み付きオイラー分割で完全マッチングを 1 つ取り出す。
