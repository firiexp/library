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
| [`RadixOrderedSet`](../datastructure/ordered_set/radix_ordered_set.cpp.html) | 32 ビットの `int` で表せる非負整数 | 追加・削除・前後検索・順位・$k$ 番目 | $O(1)$ | `int` に収まる広い非負整数の高速順序集合 |
| [`Binarytrie`](../datastructure/ordered_set/binarytrie.cpp.html) | ビット幅 $B$ の非負整数（符号付き整数型も可） | 追加・削除・全体 XOR・XOR 最小/最大・$k$ 番目 | $O(B)$ | 集合全体への XOR 作用や XOR 順での $k$ 番目 |
| [`XorMinSet`](../datastructure/ordered_set/xor_min_set.cpp.html) | 整数 | 追加・削除・集合内最小 XOR 対 | $O(\log N)$ | 動的集合における $\min_{x \neq y} (x \oplus y)$ |
| [`TopKSum`](../datastructure/ordered_set/top_k_sum.cpp.html) | 比較可能な数値型 | 追加・削除・上位/下位 $k$ 個の和 | $O(\log N)$ | $k$ が動く上位/下位 $k$ 個の総和管理 |
| [`IntervalSet`](../datastructure/interval/interval_set.cpp.html) | 整数の区間 | 区間の追加・削除・包含判定・mex | 償却 $O(\log N)$ | 連続区間をまとめて管理する（区間追加・削除） |
| [`IntervalMap`](../datastructure/interval/interval_map.cpp.html) | 整数の区間→値 | 区間代入・点取得・上書き前の区間の列挙 | 代入は $O(\log K + C)$ | $K$ 個の極大区間と代入範囲の空でない共通部分 $C$ 個を列挙。同じ値を代入する部分も含む |

### 選び方の目安
- まず値域が小さい整数 $[0, U)$ の前後検索だけなら [`FastSet`](../datastructure/ordered_set/fast_set.cpp.html) が最速。
- `int` に収まる広い非負整数で $k$ 番目・順位も欲しければ [`RadixOrderedSet`](../datastructure/ordered_set/radix_ordered_set.cpp.html)、64 ビット整数や負数・独自型・総和も扱うなら [`OrderStatisticTree`](../datastructure/ordered_set/order_statistic_tree.cpp.html)。
- XOR 関連のクエリがあるなら [`Binarytrie`](../datastructure/ordered_set/binarytrie.cpp.html) または [`XorMinSet`](../datastructure/ordered_set/xor_min_set.cpp.html)。

## 動的列（位置ベース）
どちらの動的列でも、任意の位置で要素を挿入・削除できる。区間の反転・作用・集約にも対応する。

| ライブラリ | 区間移動 | 集約演算 | 作用の条件 | 読み取り専用の操作 |
|---|---|---|---|---|
| [`ImplicitTreap`](../datastructure/ordered_set/implicit_treap.cpp.html) | `move_range` | 非可換でも可 | 恒等作用 `M::l()` を定義する | `fold`、`fold_both`、境界探索など |
| [`PackedAVLSequence`](../datastructure/ordered_set/packed_avl_sequence.cpp.html) | 専用の操作なし | 可換のみ | 恒等作用や作用の等値比較は不要 | `fold` など |

- 区間を切り取って別の位置に移す場合や、集約結果が要素の順序に依存する場合は [`ImplicitTreap`](../datastructure/ordered_set/implicit_treap.cpp.html) を使う。
- 区間和など集約演算が可換なら、[`PackedAVLSequence`](../datastructure/ordered_set/packed_avl_sequence.cpp.html) を使える。
- 列の長さ・位置が変わらないなら、まず[セグメント木・BIT・静的区間クエリの選び方](range_query_guide.html)を検討する。
