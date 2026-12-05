---
title: 最小全域木の辺別制約コスト
documentation_of: //graph/spanning_tree/mst_sensitivity.cpp
---

## 説明
無向重み付きグラフの各辺について、その辺を必ず採用する場合・使用禁止にする場合の最小全域木コストをまとめて求める。
負重み、同重み、多重辺、自己ループを扱う。

## できること
頂点数を $N$、辺数を $M$ とする。

- `mst_sensitivity(n, edges)`
  `MSTSensitivityResult` を返す。`edges` は Kruskal の `vector<KruskalEdge<long long>>` とする。時間 $O(M\log M+(N+M)\log N)$、入力・出力を含む領域 $O(M+N\log N)$
- `result.exists` / `result.cost`
  元グラフの全域木の存在と最小コスト。非連結なら `false` と `0`
- `result.forced[i]` / `result.forbidden[i]`
  入力順 `i` 番目の辺を必須／禁止にした最小コスト。実現不能なら `nullopt`（非連結時はすべて `nullopt`、連結時の自己ループは `forced` が `nullopt`・`forbidden` が `result.cost`）。

## 使い方
`n >= 1`、端点は `0..n-1` とする。返却配列の番号は `edge.idx` に依存しない。
1頂点の空の全域木はコスト0となる。

```cpp
auto result = mst_sensitivity(n, edges);
if (result.forced[i]) {
    bool can_belong_to_mst = *result.forced[i] == result.cost;
}
```

条件ごとの木の復元は行わない。

## 実装上の補足
Kruskal 法で最小全域木を1つ作り、非木辺の必須採用は木上パスの最大重み辺との交換で求める。
木辺を禁止したときの代替辺は、非木辺を重み順に処理して経路圧縮 UnionFind でパス上の未確定辺に割り当てる。
前処理は反復処理で行い、再帰は使わない。
