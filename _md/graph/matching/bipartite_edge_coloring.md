---
title: 二部グラフの最小辺彩色
documentation_of: //graph/matching/bipartite_edge_coloring.cpp
---

## 説明
二部グラフの辺を最小色数で塗り分ける。同じ頂点に接する辺には異なる色を割り当てる。

## できること
左右の頂点数を $L, R$、辺数を $M$、最大次数を $\Delta$ とする。
正則化した二部グラフの片側の頂点数を $N$ とする。
正則化後の辺と完全マッチングを求めるための補助辺を合わせた本数 $N\Delta+N$ が `int` に収まるとする。

- `pair<int, vector<int>> bipartite_edge_coloring(int l, int r, const vector<pair<int, int>> &edges)`
  色数と各辺の色を `{k, color}` で返す。`k` は最大次数 $\Delta$、`color[i]` は入力辺 `edges[i]` の色番号（`0` 以上 `k` 未満）。辺がなければ `{0, {}}` を返す。
  領域は $O(L + R + M)$。時間は $\Delta \le 2$、$\Delta=M$、$N^3 \le \Delta$ のいずれかを満たせば $O(L + R + M)$。それ以外では $\Delta$ が 2 冪なら $O(L + R + M \log \Delta)$、一般に最悪 $O(L + R + M \log M)$

## 使い方
`edges` の各要素を、左側の頂点番号 $0 \le u < L$ と右側の頂点番号 $0 \le v < R$ の組とする。色ごとに辺を集めると、各色が 1 つのマッチングになる。

```cpp
vector<pair<int, int>> edges = { {0, 0}, {1, 1}, {0, 1}, {0, 1} };
auto [k, color] = bipartite_edge_coloring(2, 2, edges);  // k == 3
vector<vector<int>> matching(k);
for (int i = 0; i < int(edges.size()); ++i) matching[color[i]].push_back(i);
```

## 実装上の補足
同じ側で次数の合計が $\Delta$ 以下の頂点をまとめ、辺を補って正則二部グラフを作る。
$N^3 \le \Delta$ なら完全マッチングに沿って多重辺にまとめて色を付ける。
それ以外では偶数次数のグラフを偶数長の閉路に沿って二分し、奇数次数のときは先に重み付きの分割で完全マッチングを 1 つ取り出す。
