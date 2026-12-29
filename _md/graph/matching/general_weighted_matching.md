---
title: 一般グラフの最大重みマッチング
documentation_of: //graph/matching/general_weighted_matching.cpp
---

## 説明
重み付き無向グラフで、選んだ辺の重みの総和が最大になるマッチングを求める。辺の本数が少なくても、総和が大きい方を選ぶ。

## できること
頂点数を $N$ とする。辺の重みと総和の型 `Cost` は符号付き整数型で、既定は `long long`。

- `static pair<Cost, vector<pair<int, int>>> GeneralWeightedMatching<Cost>::solve(int n, const vector<tuple<int, int, Cost>> &edges)`
  頂点番号が $0$ 以上 $N$ 未満の単純グラフを受け取る。`edges` の各要素 `(u, v, w)` は重み `w` の無向辺を表す。
  重みの総和の最大値と、それを達成する辺の端点対 `(u, v)`（$u<v$）の列を返す。最適解が複数あればそのうちの 1 つを返す。最大値は `Cost` に収まる必要がある。時間 $O(N^3)$、領域 $O(N^2)$

## 使い方
重みや最適解の総和が `long long` の範囲を超える場合は、128 ビット整数に対応した環境で `GeneralWeightedMatching<__int128_t>` を使う。

```cpp
vector<tuple<int, int, long long>> edges = {
    {0, 1, 6}, {1, 2, 8}, {0, 2, 4}, {2, 3, 5}
};
auto [weight, pairs] = GeneralWeightedMatching<>::solve(4, edges);  // weight = 11, pairs = [(0, 1), (2, 3)]
```

## 実装上の補足
Edmonds の重み付き花アルゴリズムを使う。重みが正の辺だけを候補にし、最初に最大重みの辺から端点が重ならないように選ぶ。

花に含まれない未マッチ頂点は、どれも双対変数の値が等しい。各頂点からこれらの頂点へ伸びる辺のうち、重みが最大の辺を記録する。増加路を見つけた後も、相手が未マッチのまま花の外に残っていれば、その辺を次の探索に使える。
