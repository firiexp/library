---
layout: page
title: 最短路・マッチング・フローの選び方
---

# 最短路・マッチング・フローの選び方

## 最短路
辺重みの条件（$0/1$・非負・負あり・グリッド・陽に辺を持たない・全対・$K$ 番目）で選ぶ。

| ライブラリ | 対象グラフ・重み | 計算量目安 | 向く場面 |
|---|---|---|---|
| [`grid_bfs`](../graph/shortest_path/grid_bfs.cpp.html) | 4 近傍グリッド（重み 1） | $O(HW)$ | 迷路・グリッド上の距離と経路復元 |
| [`bfs01`](../graph/shortest_path/bfs01.cpp.html) | 重み $0$ または $1$ | $O(V + E)$ | 01-BFS（ダイクストラより軽量） |
| [`dijkstra`](../graph/shortest_path/dijkstra.cpp.html) | 非負重み（単一始点） | $O((V + E)\log V)$ | 非負重み最短路・経路復元・最短路数え上げの基本 |
| [`dijkstra_radix_heap`](../graph/shortest_path/dijkstra_radix_heap.cpp.html) | 非負整数重み（単一始点） | $O(E + V \log D)$ | 密・大グラフでヒープ操作を削りたいとき |
| [`dijkstra_to`](../graph/shortest_path/dijkstra_to.cpp.html) | 非負整数重み（2 頂点間 `s -> t`） | $O(V + EB)$（GCC・Clang、$B$ は距離型のビット数） | `t` までの最短距離が確定したら経路を復元 |
| [`generated_shortest_path`](../graph/shortest_path/generated_shortest_path.cpp.html) | 辺をコールバック生成する非負重み | $O((V + E)\log V)$ | 隣接リストを陽に構築せず状態遷移を辿るとき |
| [`bellman_ford`](../graph/shortest_path/bellman_ford.cpp.html) | 負辺あり（負閉路検知付き） | $O(VE)$ | 負辺・負閉路の影響判定が必要なとき |
| [`floyd_warshall`](../graph/shortest_path/floyd_warshall.cpp.html) | 全頂点対（負辺可） | $O(V^3)$ | $V \le 500$ 程度の全対最短距離・負閉路判定 |
| [`k_shortest_walk`](../graph/shortest_path/k_shortest_walk.cpp.html) | 非負重み（$K$ 番目の最短ウォーク） | $O((E + V)\log V + K \log K)$ | `s -> t` の短い方から $K$ 本のウォーク長 |

## マッチング・割当
二部グラフか一般グラフか、重みの有無と復元内容で選ぶ。

| ライブラリ | グラフ種別 | 重み | 求めるもの |
|---|---|---|---|
| [`HopcroftKarp`](../graph/matching/hopcroft_karp.cpp.html) | 二部グラフ | なし | 最大マッチング・最小頂点被覆・最大独立集合（$O(E\sqrt{V})$） |
| [`bipartite_matching_forest`](../graph/matching/bipartite_matching_forest.cpp.html) | 二部グラフ | なし | 多始点 BFS による高速最大マッチング（大入力・ランダム系で高速） |
| [`bipartite_matching_lexmin`](../graph/matching/bipartite_matching_lexmin.cpp.html) | 二部グラフ | なし | 辞書順最小の最大マッチング |
| [`bipartite_maximum_matching_edges`](../graph/matching/bipartite_maximum_matching_edges.cpp.html) | 二部グラフ | なし | 必須辺・可能辺・不要辺の分類 |
| [`bipartite_minimum_edge_cover`](../graph/matching/bipartite_minimum_edge_cover.cpp.html) | 二部グラフ | なし | 最小辺被覆 |
| [`bipartite_edge_coloring`](../graph/matching/bipartite_edge_coloring.cpp.html) | 二部グラフ | なし | 最小辺彩色（最大次数色） |
| [`dag_minimum_path_cover`](../graph/matching/dag_minimum_path_cover.cpp.html) | DAG | なし | 最小頂点素パス被覆 |
| [`hungarian`](../graph/matching/hungarian.cpp.html) | 完全二部グラフ | あり | 最小重み完全マッチング（割当問題、$O(N^3)$） |
| [`GeneralMatching`](../graph/matching/general_matching.cpp.html) | 一般無向グラフ | なし | 最大マッチング（Blossom 法） |
| [`GeneralWeightedMatching`](../graph/matching/general_weighted_matching.cpp.html) | 一般無向グラフ | あり | 最大重みマッチング（Blossom 法） |

## フロー・最小カット
既定の型引数はいずれも `long long`（[`Dinic`](../flow/max_flow/dinic.cpp.html) は `directed = true`）。

| ライブラリ | 用途 | 特徴 |
|---|---|---|
| [`Dinic`](../flow/max_flow/dinic.cpp.html) | 最大流・最小カット | 標準候補。`min_cut`・`min_cut_sides`・`change_edge`・`flow_scaling` 付き |
| [`HLPP`](../flow/max_flow/hlpp.cpp.html) | 最大流（超密・巨大グラフ） | 流量だけ欲しいときに Dinic より速い場合がある |
| [`MaxFlowLowerBound`](../flow/max_flow/maxflow_lower_bound.cpp.html) | 下限制約付き最大/最小流・循環流 | 辺ごとの下限・上限と流量復元 |
| [`PrimalDual`](../flow/min_cost_flow/primaldual.cpp.html) | 最小費用流（`s -> t`） | `flow`・`slope`（流量ごとの折れ線）・負費用辺（負閉路なし）対応 |
| [`MinimumCostBFlow`](../flow/min_cost_flow/minimum_cost_b_flow.cpp.html) | 最小費用 $b$-flow（下限・負閉路可） | 頂点収支＋辺下限/上限＋負閉路も扱える最も一般的な最小費用流 |
| [`ProjectSelectionProblem`](../flow/min_cut/project_selection_problem.cpp.html) | 二値変数の利益最大化（燃やす埋める） | 最小カットへの変換を自動化（[モデリングガイド](project_selection_modeling.html)） |
| [`MultiProjectSelection`](../flow/min_cut/multi_project_selection.cpp.html) | 多値変数の費用最小化 | 各変数が $K_i$ 状態をとる燃やす埋める（[モデリングガイド](project_selection_modeling.html)） |
| [`stoer_wagner`](../flow/min_cut/stoer_wagner.cpp.html) | 無向グラフの全域最小カット | $s, t$ を固定しない最小カット（$O(V^3)$） |
| [`GomoryHuTree`](../flow/min_cut/gomory_hu_tree.cpp.html) | 全頂点対最小カット | 複数ペアの無向最小カットクエリに $O(1)$〜$O(\log V)$ で回答 |
