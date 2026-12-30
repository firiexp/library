---
layout: page
title: 2次元クエリ・区間統計の選び方
---

# 2次元クエリ・区間統計の選び方

## 2 次元区間クエリ
オフラインで処理できるか、座標が密か疎か、更新の形（点 vs 長方形）で選ぶ。

| ライブラリ | オンライン / オフライン | 更新 | クエリ | 座標 |
|---|---|---|---|---|
| [`StaticRectangleSum`](../datastructure/range_query_2d/static_rectangle_sum.cpp.html) | オフライン | なし（初期点群のみ） | 長方形和 | 疎（任意座標） |
| [`StaticRectangleAddRectangleSum`](../datastructure/range_query_2d/static_rectangle_add_rectangle_sum.cpp.html) | オフライン | 初期長方形加算のみ | 長方形和 | 疎（任意座標） |
| [`PointAddRectangleSum`](../datastructure/range_query_2d/point_add_rectangle_sum.cpp.html) | オフライン（操作順） | 点加算 | 長方形和 | 疎（任意座標） |
| [`RectangleAddPointGet`](../datastructure/range_query_2d/rectangle_add_point_get.cpp.html) | オフライン（操作順） | 長方形加算 | 点取得 | 疎（任意座標） |
| [`RectangleAddRectangleSum`](../datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp.html) | オフライン（操作順） | 長方形加算 | 長方形和 | 疎（任意座標） |
| [`FenwickTree2D`](../datastructure/range_query_2d/fenwick_tree_2d.cpp.html) | オンライン | 点加算 | 長方形和 | 密（$H \times W$ 配列） |
| [`KDTree`](../datastructure/range_query_2d/kd_tree.cpp.html) | オンライン | なし（初期点群のみ） | 長方形和・最近傍点・半開長方形内や閉円板内の点の列挙 | 疎（`long long` 座標） |

## 配列の区間統計・Wavelet Matrix
区間内の種類数・頻度・$k$ 番目・最頻値・mex・転倒数などは、専用ライブラリを使うと短い記述で高速に解ける。

| ライブラリ | 更新 | クエリ内容 | 形態 |
|---|---|---|---|
| [`WaveletMatrix`](../datastructure/wavelet_matrix/wavelet_matrix.cpp.html) | なし | $k$ 番目・値域頻度・前後値・頻度上位 $k$ 件 | オンライン |
| [`WeightedWaveletMatrix`](../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp.html) | なし | 値域内の個数と重み和・$k$ 番目の値・上限付き和 | オンライン |
| [`DynamicWeightedWaveletMatrix`](../datastructure/wavelet_matrix/dynamic_weighted_wavelet_matrix.cpp.html) | 1点の値の変更（候補を事前登録）・重みの加算や代入 | 値域内の個数と重み和・$k$ 番目の値 | オンライン |
| [`StaticRangeDistinct`](../datastructure/range_statistics/static_range_distinct.cpp.html) | なし | 区間内の異なる値の種類数 | オンライン |
| [`offline_range_distinct`](../datastructure/range_statistics/offline_range_distinct.cpp.html) | なし | 区間内の種類数（一括計算でより軽量） | オフライン |
| [`StaticRangeDistinctReport`](../datastructure/range_statistics/static_range_distinct_report.cpp.html) | なし | 区間内で各値が最初に現れる添字を列挙 | オンライン |
| [`StaticRangeDistinctSum`](../datastructure/range_statistics/static_range_distinct_sum.cpp.html) | なし | 重複を除いた値の重み和 | オンライン |
| [`PointSetRangeDistinct`](../datastructure/range_statistics/point_set_range_distinct.cpp.html) | 1 点変更 | 区間内の種類数 | オンライン |
| [`StaticRangeFrequency`](../datastructure/range_statistics/static_range_frequency.cpp.html) | なし | 区間内の指定値 `x` の出現回数 | オンライン |
| [`PointSetRangeFrequency`](../datastructure/range_statistics/point_set_range_frequency.cpp.html) | 1 点変更 | 区間内の指定値 `x` の出現回数 | オンライン |
| [`offline_range_kth_smallest`](../datastructure/range_statistics/offline_range_kth_smallest.cpp.html) | なし | 区間内 $k$ 番目に小さい値（一括計算） | オフライン |
| [`static_range_sum_leq`](../datastructure/range_statistics/static_range_sum_leq.cpp.html) | なし | 区間内で $x$ 以下の要素の個数と和 | オフライン |
| [`StaticRangeMode`](../datastructure/range_statistics/static_range_mode.cpp.html) | なし | 区間最頻値とその頻度 | オンライン |
| [`StaticRangeMex`](../datastructure/range_statistics/static_range_mex.cpp.html) | なし | 区間 mex | オンライン |
| [`static_range_inversions`](../datastructure/range_statistics/static_range_inversions.cpp.html) | なし | 区間内の転倒数 | オフライン |

### 選び方の目安
- オフラインで一括回答できる問題では、専用オフライン版（[`StaticRectangleSum`](../datastructure/range_query_2d/static_rectangle_sum.cpp.html)・[`offline_range_distinct`](../datastructure/range_statistics/offline_range_distinct.cpp.html)・[`offline_range_kth_smallest`](../datastructure/range_statistics/offline_range_kth_smallest.cpp.html) など）がメモリ・速度ともに有利。
- 静的配列で多様な値域クエリ（$k$ 番目＋頻度＋前後値）をまとめて処理したいなら [`WaveletMatrix`](../datastructure/wavelet_matrix/wavelet_matrix.cpp.html)。
- 独自の区間集計をオフラインで処理したい場合は [`Mo`](../util/offline/mo.cpp.html) / [`Rollback Mo`](../util/offline/rollback_mo.cpp.html) / [`更新付き Mo`](../util/offline/mo_with_updates.cpp.html) も検討する。
