---
title: 最小全域木(Kruskal法)
documentation_of: //graph/spanning_tree/kruskal.cpp
---

## 説明
重み付き無向グラフの最小全域木を求める。

## できること
頂点数を $N$、辺数を $M$、逆アッカーマン関数を $\alpha$ とする。$N, M$ は `int` に収まる必要がある。
辺の重みとその総和の型を `T` とする。`T` が整数型なら、返す最小全域木の重みの総和が `T` に収まる必要がある。

- `KruskalEdge<T>(int from, int to, T cost, int idx = -1)`
  頂点 `from` と `to` を結ぶ重み `cost` の辺を作る。辺番号は `idx` で指定する。`idx = -1` なら `edges` の添字を使う。$O(1)$
- `KruskalResult<T> kruskal(int n, vector<KruskalEdge<T>> edges)`
  最小全域木が存在すれば `exists = true`、重みの総和 `cost`、採用順の辺番号列 `edge_id` を返す。非連結なら `{false, 0, {}}`、$N \leq 1$ なら `{true, 0, {}}` を返す。同じ重みの辺は辺番号の昇順に調べる。重みが 64 ビット以下の整数なら $O(N + M\alpha(N))$、それ以外は $O(N + M\log M)$

## 使い方

```cpp
vector<KruskalEdge<long long>> edges = { {0, 1, 5}, {0, 2, 1}, {1, 2, 2} };
auto res = kruskal(3, std::move(edges));
auto cost = res.cost;    // 3
auto ids = res.edge_id;  // {1, 2}
```

## 実装上の補足
重みが 64 ビット以下の整数で辺が多いときは、重みの範囲に応じて計数ソートや基数ソートを使う。
密なグラフ向けの処理では、軽い辺を先に調べ、両端がすでに連結な辺を残りの候補から除く。
