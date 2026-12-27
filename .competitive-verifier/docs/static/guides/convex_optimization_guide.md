---
layout: page
title: CHT・凸最適化の選び方
---

# CHT・凸最適化の選び方

一次関数 $ax + b$ の最小値/最大値クエリや、区分線形凸関数の管理は「傾きやクエリ $x$ の単調性」「線分追加・取り消しの有無」で選ぶ。

| ライブラリ | 傾きの順 | 線分追加 | クエリ $x$ | 計算量 | 向く場面 |
|---|---|---|---|---|---|
| [`MonotonicCHT`](../datastructure/cht/monotoniccht.cpp.html) | 単調 | 不可 | 任意（単調なら償却 $O(1)$） | 追加償却 $O(1)$、クエリ $O(\log N)$ / 償却 $O(1)$ | DP 遷移で傾きが単調なときの最速候補 |
| [`DynamicCHT`](../datastructure/cht/dynamic_cht.cpp.html) | 任意 | 不可 | 任意（事前不要） | $O(\log N)$ | 傾きも $x$ も任意順のオンライン直線 CHT |
| [`LiChaoTree`](../datastructure/cht/li_chao_tree.cpp.html) | 任意 | 可 | 事前に $x$ 座標列が必要 | 直線 $O(\log X)$、線分 $O(\log^2 X)$ | クエリ座標が既知、または線分追加が必要なとき |
| [`OnlineLiChaoTree`](../datastructure/cht/li_chao_tree.cpp.html) | 任意 | 可 | 事前不要（座標範囲 $[L, R)$ 指定） | 直線 $O(\log U)$、線分 $O(\log^2 U)$ | オンラインで線分追加もしたいとき |
| [`UndoableLiChaoTree`](../datastructure/cht/undoable_li_chao_tree.cpp.html) | 任意 | 可 | 事前に $x$ 座標列が必要 | 直線 $O(\log X)$、線分 $O(\log^2 X)$、undo あり | 木上 DFS や Rollback と組み合わせる CHT |
| [`SlopeTrick`](../datastructure/cht/slope_trick.cpp.html) | — | — | 最小値・区分線形凸関数の更新 | 傾斜加算 $O(\log N)$、最小値 $O(1)$ | 凸関数 $f(x)$ への $|x - a|$ 加算・累積 min・シフト |

### 選び方の目安
- 傾きが単調ならまず [`MonotonicCHT`](../datastructure/cht/monotoniccht.cpp.html)（クエリ $x$ も単調ならさらに速い）。
- 線分追加がなく傾きが任意なら [`DynamicCHT`](../datastructure/cht/dynamic_cht.cpp.html) が座標管理不要で簡潔。
- 区間 $[l, r)$ に限った線分追加、または `undo` / `rollback` が必要なら [`LiChaoTree`](../datastructure/cht/li_chao_tree.cpp.html) / [`UndoableLiChaoTree`](../datastructure/cht/undoable_li_chao_tree.cpp.html)。
- 凸関数の DP 自体を管理する（$\min_{y \le x} f(y)$、絶対値加算、2 凸関数のマージ）なら [`SlopeTrick`](../datastructure/cht/slope_trick.cpp.html)。
- コスト関数が Monge 性を満たす DP の高速化（SMAWK・Aliens DP・分割統治 DP・LARSCH）は[Monge DP の選び方](monge_dp.html)を参照。
