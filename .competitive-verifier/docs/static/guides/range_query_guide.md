---
layout: page
title: セグメント木・BIT・静的区間クエリの選び方
---

# セグメント木・BIT・静的区間クエリの選び方

## 更新あり（1 次元）
操作の種類（1 点更新 / 区間作用 / 永続 / 疎な座標 / 特殊操作）で選ぶ。

| ライブラリ | 更新 | クエリ | 計算量 | 向く場面 |
|---|---|---|---|---|
| [`BIT`](../datastructure/segmenttree/binaryindexedtree.cpp.html) | 1 点加算 | 区間和・`lower_bound` | $O(\log N)$ | 可換群の和・最も軽量で速い |
| [`RangeAddRangeSumBIT`](../datastructure/segmenttree/range_add_range_sum_bit.cpp.html) | 区間定数/一次関数加算 | 区間和・点取得/代入 | $O(\log N)$ | モノイド定義なしで区間加算・等差数列加算 |
| [`SegmentTree`](../datastructure/segmenttree/segtree.cpp.html) | 1 点代入/合成 | 区間積・二分探索 | $O(\log N)$ | 非可換含む一般モノイドの基本形 |
| [`DualSegmentTree`](../datastructure/segmenttree/dualsegtree.cpp.html) | 区間作用 | 1 点取得 | $O(\log N)$ | 区間集約が不要で点取得だけのとき |
| [`LazySegmentTree`](../datastructure/segmenttree/lazysegtree.cpp.html) | 区間作用・1 点代入 | 区間積・二分探索 | $O(\log N)$ | 区間更新＋区間集約の標準（[頻出モノイド集](lazy_segtree_monoids.html)） |
| [`SegmentTreeBeats`](../datastructure/segmenttree/segbeats.cpp.html) | 区間 chmin/chmax/加算 | 区間 min/max/和 | 償却 $O(\log N)$〜$O(\log^2 N)$ | 区間 chmin・chmax と和の併用 |
| [`SortableSegmentTree`](../datastructure/segmenttree/sortable_segtree.cpp.html) | 区間ソート・1 点代入 | 区間積 | 償却 $O(\log N)$ | 区間昇順/降順ソート＋モノイド積 |
| [`DynamicSegmentTree`](../datastructure/segmenttree/dynamic_segtree.cpp.html) | 1 点代入/合成 | 区間積・二分探索 | $O(\log U)$ | 座標圧縮しづらい広い添字（$U \le 2^{62}$） |
| [`DynamicLazySegmentTree`](../datastructure/segmenttree/dynamic_lazy_segtree.cpp.html) | 区間作用・1 点代入 | 区間積・二分探索 | $O(\log U)$ | 広い添字＋区間作用（`initial(len)` が必要） |
| [`PersistentSegmentTree`](../datastructure/segmenttree/persistent_segtree.cpp.html) | 1 点更新（版追加） | 過去版の区間積・探索 | $O(\log N)$ | 過去バージョン参照・2 版差分探索（[カーソルガイド](persistent_segtree_cursor.html)） |
| [`PersistentLazySegmentTree`](../datastructure/segmenttree/persistent_lazy_segtree.cpp.html) | 区間作用・区間コピー | 過去版の区間積・探索 | $O(\log N)$ | 区間コピー・永続遅延更新 |

## 更新なし（静的区間・スライディング）
配列が更新されない場合は、演算の性質とクエリ形状に合わせて前計算構造を選ぶと定数倍と計算量が下がる。

| ライブラリ | 必要な演算の性質 | 前計算 | クエリ | 向く場面 |
|---|---|---|---|---|
| [`StaticRangeMinimum`](../datastructure/static_range/static_range_minimum.cpp.html) | 最小値（比較可能型） | $O(N)$ | $O(1)$ | 静的な区間最小値を線形領域で求める |
| [`SparseTable`](../datastructure/static_range/sparsetable.cpp.html) | 結合則＋冪等則（min, max, gcd, bit演算） | $O(N \log N)$ | $O(1)$ | 任意の冪等半群での $O(1)$ クエリ |
| [`DisjointSparseTable`](../datastructure/static_range/disjoint_sparse_table.cpp.html) | 結合則のみ（半群・行列積など） | $O(N\log\log N)$ | $O(1)$ | 逆元も冪等性もない演算の静的 $O(1)$ クエリ |
| [`SWAG`](../datastructure/static_range/swag.cpp.html) | 結合則のみ（キュー方向） | — | 償却 $O(1)$ | 右端追加・左端削除の尺取り法 |
| [`TwoStackDeque`](../datastructure/static_range/swag_deque.cpp.html) | 結合則のみ（両端） | — | 償却 $O(1)$ | 両端への追加・削除＋全体集約 |
| [`sliding_window`](../datastructure/static_range/slidingwindow.cpp.html) | 全順序（min / max） | — | 償却 $O(1)$ | 固定幅スライド最小/最大値・単調キュー |

### 選び方の目安
- 静的 RMQ だけなら [`StaticRangeMinimum`](../datastructure/static_range/static_range_minimum.cpp.html)（前処理 $O(N)$、クエリ $O(1)$）。
- 静的区間で非冪等（和や行列積など）を $O(1)$ で答えるなら [`DisjointSparseTable`](../datastructure/static_range/disjoint_sparse_table.cpp.html)。
- 単なる区間和・点加算なら [`SegmentTree`](../datastructure/segmenttree/segtree.cpp.html) より [`BIT`](../datastructure/segmenttree/binaryindexedtree.cpp.html) が短く速い。
