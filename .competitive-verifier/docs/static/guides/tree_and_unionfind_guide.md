---
layout: page
title: 木のパス・LCA・UnionFind の選び方
---

# 木のパス・LCA・UnionFind の選び方

## 静的な木のパス・LCA・部分木クエリ
求める情報（LCA だけ / `jump` / パス集約 / 部分木 / 距離区間 / 圧縮木）で選ぶ。

| ライブラリ | 主な機能 | 前計算 | クエリ | 向く場面 |
|---|---|---|---|---|
| [`LCA`](../tree/path/lca.cpp.html) | `lca`, `dist` | $O(N)$ | $O(1)$ | 静的木の LCA・距離の最速標準 |
| [`SchieberVishkinLCA`](../tree/path/schieber_vishkin.cpp.html) | `lca` | $O(N)$ | $O(1)$ | ビット演算による定数時間 LCA |
| [`JumpOnTree`](../tree/path/jump_on_tree.cpp.html) | `lca`, `dist`, `ancestor`, `jump` | $O(N)$ | $O(\log N)$ | `jump(u, v, k)` や $k$ 番目の祖先が主目的 |
| [`HeavyLightDecomposition`](../tree/path/hld.cpp.html) | パス/部分木分解、`lca`, `dist`, `jump`, `rerooted_*`, `path_intersection` | $O(N)$ | $O(\log N)$ | セグ木・BIT と組む汎用木クエリ（[連携レシピ](hld_recipes.html)） |
| [`VertexAddPathSum`](../tree/path/vertex_add_path_sum.cpp.html) | 頂点加算・パス和 | $O(N)$ | $O(\log N)$ | 1点加算とパス和だけを扱う場合 |
| [`SubtreeRanges`](../tree/subtree/subtree_ranges.cpp.html) | 部分木を連続区間 `[l, r)` に変換 | $O(N)$ | $O(1)$ | 部分木クエリだけなら HLD より軽量 |
| [`AuxTree`](../tree/subtree/auxtree.cpp.html) | 補助木（Virtual Tree）構築、`lca`, `dist` | $O(N)$ | $O(K\log K)$ / $O(K)$ | クエリごとに指定頂点集合だけで木 DP する |
| [`DSUonTree`](../tree/subtree/dsu_on_tree.cpp.html) | 全頂点の部分木オフライン集計 | $O(N)$ | 合計 $O(N\log N)$ | 部分木ごとの種類数・頻度などオフライン集計 |
| [`ReRooting`](../tree/subtree/rerooting.cpp.html) | 全方位木 DP | — | $O(N)$ | 全頂点を根とした木 DP の値の一括計算 |
| [`StaticTopTree`](../tree/subtree/static_top_tree.cpp.html) | 1 点更新付き木 DP | $O(N)$ | $O(\log N)$ | 頂点値更新に対して木全体の DP 値を維持 |
| [`NearestActiveVertex`](../tree/subtree/nearest_active_vertex.cpp.html) | 有効頂点の切替・最近傍有効頂点 | $O(N)$ | $O(\log N)$ | 動的色塗り木の最近傍クエリ |
| [`CentroidDecomposition`](../tree/centroid/centroid_decomposition.cpp.html) | 重心分解（[`QueryHelper`](../tree/centroid/centroid_decomposition_query_helper.cpp.html)・[`RangeContourSum`](../tree/centroid/range_contour_sum.cpp.html)・[`RangeContourAdd`](../tree/centroid/range_contour_add.cpp.html)） | $O(N\log N)$ | $O(\log N)$〜$O(\log^2 N)$ | パス長・距離区間 $[l, r)$ に関するクエリ |
| [`tree_mo_solve`](../tree/path/tree_mo.cpp.html) | オフラインのパス上集計 | — | $Q$ 件の合計 $O(N\sqrt Q+Q+N)$（頂点の追加・削除と回答が定数時間の場合） | パス上の種類数などセグ木に載せにくい集計 |

## 動的な森（辺の追加・削除あり）

| ライブラリ | 辺の追加・削除 | 更新・集約対象 | 計算量 |
|---|---|---|---|
| [`LinkCutTree`](../tree/dynamic_tree/link_cut_tree.cpp.html) | 可 | パス集約（非可換可）・`lca`・`dist`・`jump`・パス二分探索 | 償却 $O(\log N)$ |
| [`LazyLinkCutTree`](../tree/dynamic_tree/lazy_link_cut_tree.cpp.html) | 可 | パス区間作用＋パス集約・`lca`・`dist`・`jump` | 償却 $O(\log N)$ |
| [`EulerTourTree`](../tree/dynamic_tree/euler_tour_tree.cpp.html) | 可 | 連結成分・部分木への加算、頂点数と和の取得 | 期待償却 $O(\log N)$（辺のハッシュ値が一様に分布するとき） |

## UnionFind（素集合データ構造）

| ライブラリ | 追加機能 | 計算量 | 向く場面 |
|---|---|---|---|
| [`UnionFind`](../datastructure/unionfind/unionfind.cpp.html) | 併合・連結判定・サイズ・`groups()` | 償却 $O(\alpha(N))$ | 通常の連結成分管理 |
| [`QuickFind`](../datastructure/unionfind/quickfind.cpp.html) | 各成分の頂点一覧を常時保持 | 併合償却 $O(\log N)$、参照 $O(1)$ | マージテクで成分内全頂点を走査したいとき |
| [`WeightedUnionFind`](../datastructure/unionfind/weightedunionfind.cpp.html) | ポテンシャル差分制約（非可換群可） | 償却 $O(\alpha(N))$ | 差分制約・整合性判定 |
| [`UndoableUnionFind`](../datastructure/unionfind/undoableunionfind.cpp.html) | `undo` / `snapshot` / `rollback` | $O(\log N)$ | オフライン動的連結性・Rollback Mo |
| [`UndoableWeightedUnionFind`](../datastructure/unionfind/undoable_weighted_unionfind.cpp.html) | ポテンシャル差分＋`undo`/`rollback` | $O(\log N)$ | 取り消し可能な差分制約・矛盾成分判定 |
| [`PartiallyPersistentUnionFind`](../datastructure/unionfind/partially_persistent_unionfind.cpp.html) | 過去時刻 $t$ の連結判定・サイズ・併合時刻 | $O(\log N)$ | 辺を順に追加したときの「いつ連結になったか」 |
| [`PersistentUnionFind`](../datastructure/unionfind/persistent_unionfind.cpp.html) | 任意バージョンからの分岐更新 | $O(\log^2 N)$ | 木構造に履歴が分岐する完全永続 UF |
| [`RangeParallelUnionFind`](../datastructure/unionfind/range_parallel_unionfind.cpp.html) | 長さ $L$ の 2 区間を対応要素ごとに一括併合 | 合計 $O(N\log N)$ | 回文制約・文字列一致制約の区間併合 |
