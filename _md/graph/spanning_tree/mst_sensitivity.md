---
title: 最小全域木の辺別制約コスト
documentation_of: //graph/spanning_tree/mst_sensitivity.cpp
---

## 説明
無向グラフの各辺について、その辺を必ず使う場合と使わない場合の最小全域木のコストを求める。
負の重み、同じ重みの辺、多重辺、自己ループを扱える。

## できること
頂点数を $N$、辺数を $M$ とする。$N \geq 1$ とし、頂点番号は $0$ から $N-1$ までとする。
元のグラフと各制約のもとでの最小全域木のコストは、いずれも `long long` に収まる必要がある。

- `MSTSensitivityResult mst_sensitivity(int n, const vector<KruskalEdge<long long>> &edges)`
  各辺の制約に対する最小コストをまとめて返す。時間 $O(N+M\log N)$、領域 $O(N+M)$

結果の添字 `i` は `edges` の添字に対応する。`edge.idx` は使わない。

- `result.exists` / `result.cost`
  全域木が存在すれば `true` とその最小コスト、非連結なら `false` と `0`。
- `result.forced[i]`
  辺 `i` を必ず使う場合の最小コスト。非連結または辺 `i` が自己ループなら `nullopt`。
- `result.forbidden[i]`
  辺 `i` を使わない場合の最小コスト。辺 `i` を除いたグラフが非連結なら `nullopt`。

## 使い方
`forced[i]` が元の最小コストに等しければ、辺 `i` を含む最小全域木が存在する。

```cpp
vector<KruskalEdge<long long>> edges = { {0, 1, 2}, {1, 2, 3}, {0, 2, 4} };
auto result = mst_sensitivity(3, edges);
bool can_use = result.forced[2] == result.cost;
```

## 実装上の補足
辺を重みの昇順に基数ソートし、Kruskal 法で最小全域木を1つ作る。
自己ループ以外の非木辺を必ず使う場合は、両端が初めて連結になったときに採用した木辺を外す。
成分の併合順を記録した UnionFind の親をたどると、この木辺が分かる。

木辺を禁止する場合は、非木辺を軽い順に調べ、両端を結ぶ木上の経路で代替辺が未確定の各辺に割り当てる。
代替辺が決まった木辺は縮約し、以降の探索で飛ばす。
