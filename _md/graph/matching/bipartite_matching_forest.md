---
title: 二部グラフの最大マッチング（多始点BFS）
documentation_of: //graph/matching/bipartite_matching_forest.cpp
---

## 説明
二部グラフの辺をまとめて受け取り、最大マッチングを 1 つ求める。

## できること
左頂点数を $L$、右頂点数を $R$、辺数を $M$、$V = L + R$ とする。$L, R, M$ はそれぞれ `int` に収まる必要がある。

- `vector<int> bipartite_matching_forest(int l, int r, const vector<pair<int, int>>& edges)`
  各左頂点にマッチする右頂点の番号を長さ $L$ の配列で返す（未マッチは `-1`）。
  辺 `(a, b)` は左 $0 \le a < L$ と右 $0 \le b < R$ を結び、多重辺を許す。
  時間 $O((V + M)\sqrt{V})$、領域 $O(V + M)$

## 使い方
最小頂点被覆や辺追加後の再計算が必要な場合は [Hopcroft-Karp法](hopcroft_karp.cpp.html) を使う。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 0}, {1, 1} };
auto match = bipartite_matching_forest(3, 2, edges);  // {1, 0, -1}
```

## 実装上の補足
頂点数が少ない側から隣接表を作る。辺数が $4\min(L,R)$ 未満なら次数 1 の頂点を優先し、それ以外では長さ 3 までの増加路を使って初期マッチングを作る。
未マッチの頂点を根とする交互木を多始点 BFS で同時に伸ばす。
3 回の探索で最大と判定できなければ、逆向きの隣接表も作り、[Hopcroft-Karp法](hopcroft_karp.cpp.html) と共通の処理で増加路を探す。
