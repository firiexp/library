---
layout: page
title: 順序付き集合・動的列の選び方
---

# 順序付き集合・動的列の選び方

## 順序付き集合（値ベース）
値の追加・削除・前後検索・$k$ 番目取得などを行う構造は、値の型・値域・必要な操作で選ぶ。

| ライブラリ | 値域・型 | 主な操作 | 計算量目安 | 向く場面 |
|---|---|---|---|---|
| [`OrderStatisticTree`](../datastructure/ordered_set/order_statistic_tree.cpp.html) | 比較可能な任意型 | 追加・削除・前後検索・順位・$k$ 番目・下位 $k$ 個和 | $O(\log N)$ | 汎用的な順序木（多重集合・任意型・値和付き） |
| [`FastSet`](../datastructure/ordered_set/fast_set.cpp.html) | $[0, U)$ の整数 | 追加・削除・前後検索 | $O(\log_{64} U)$ | 値域 $U \le 10^7$ 程度の超高速前後検索・mex 管理 |
| [`RadixOrderedSet`](../datastructure/ordered_set/radix_ordered_set.cpp.html) | 非負整数（最大 $64$ bit） | 追加・削除・前後検索・順位・$k$ 番目 | $O(\log U)$ | 値域が広い非負整数の高速順序集合 |
| [`Binarytrie`](../datastructure/ordered_set/binarytrie.cpp.html) | 符号なし整数（bit 幅固定） | 追加・削除・全体 XOR・XOR 最小/最大・$k$ 番目 | $O(B)$ | 集合全体への XOR 作用や XOR 順での $k$ 番目 |
| [`XorMinSet`](../datastructure/ordered_set/xor_min_set.cpp.html) | 整数 | 追加・削除・集合内最小 XOR 対 | $O(\log N)$ | 動的集合における $\min_{x \neq y} (x \oplus y)$ |
| [`TopKSum`](../datastructure/ordered_set/top_k_sum.cpp.html) | 比較可能な数値型 | 追加・削除・上位/下位 $k$ 個の和 | $O(\log N)$ | $k$ が動く上位/下位 $k$ 個の総和管理 |
| [`IntervalSet`](../datastructure/interval/interval_set.cpp.html) | 整数の区間 | 区間の追加・削除・包含判定・mex | 償却 $O(\log N)$ | 連続区間をまとめて管理する（区間追加・削除） |
| [`IntervalMap`](../datastructure/interval/interval_map.cpp.html) | 整数の区間→値 | 区間代入・点取得・変化した区間の列挙 | 償却 $O(\log N)$ | 配列の区間上書き（ODT 的な管理） |

### 選び方の目安
- まず値域が小さい整数 $[0, U)$ の前後検索だけなら [`FastSet`](../datastructure/ordered_set/fast_set.cpp.html) が最速。
- 広い非負整数で $k$ 番目・順位も欲しければ [`RadixOrderedSet`](../datastructure/ordered_set/radix_ordered_set.cpp.html)、負数や独自型・総和も扱うなら [`OrderStatisticTree`](../datastructure/ordered_set/order_statistic_tree.cpp.html)。
- XOR 関連のクエリがあるなら [`Binarytrie`](../datastructure/ordered_set/binarytrie.cpp.html) または [`XorMinSet`](../datastructure/ordered_set/xor_min_set.cpp.html)。

## 動的列（位置ベース）
列への任意位置の挿入・削除・分割・結合・区間反転・区間作用・区間集約を扱う構造。

| ライブラリ | 区間反転 | 分割・結合 | 区間作用・集約 | 特徴 |
|---|---|---|---|---|
| [`ImplicitTreap`](../datastructure/ordered_set/implicit_treap.cpp.html) | 可 | 可 | 可（`T/L/f/g/h/e/l`） | 反転・区間移動・任意分割結合まで全部入り |
| [`PackedAVLSequence`](../datastructure/ordered_set/packed_avl_sequence.cpp.html) | 不可 | 可 | 可（`l()` / `==` 不要） | ブロック化 AVL 木でメモリ・定数倍が軽い |

- 区間反転や複雑な区間並べ替えが必要なら [`ImplicitTreap`](../datastructure/ordered_set/implicit_treap.cpp.html)。
- 反転が不要で挿入・削除・区間更新・集約を速く処理したいなら [`PackedAVLSequence`](../datastructure/ordered_set/packed_avl_sequence.cpp.html)。
- 列の長さ・位置が変わらないなら、まず[セグメント木・BIT・静的区間クエリの選び方](range_query_guide.html)を検討する。
