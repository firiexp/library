---
title: 無向グラフの長さ4の閉路数
documentation_of: //graph/subgraph/count_c4.cpp
---

## 説明
無向グラフの長さ4の閉路（$C_4$）の総数や、各辺を含む閉路の個数を求める。向かい合う頂点を結ぶ弦がある閉路も数える。

## できること
頂点数を $N$、辺数を $M$、多重辺をまとめた後の辺数を $K$ とする。

- `long long count_c4(int n, const vector<pair<int, int>> &edges)`
  単純無向グラフの長さ4の閉路の総数を返す（多重辺は含めない）。時間 $O(N+M\sqrt{M})$、領域 $O(N+M)$
- `vector<long long> count_c4_per_edge(int n, const vector<pair<int, int>> &edges)`
  各辺を含む長さ4の閉路の個数を入力順に返す。多重辺は別の辺として数える。時間 $O(N+M+K\sqrt{K})$、領域 $O(N+M)$

## 使い方
頂点番号は $0$ から $N-1$ とし、各無向辺を1回ずつ渡す。自己ループは含めない。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 3}, {3, 0} };
long long cycles = count_c4(4, edges); // 1
edges.emplace_back(1, 0);
auto counts = count_c4_per_edge(4, edges); // {1, 2, 2, 2, 1}
```

## 実装上の補足
次数の小さい頂点から順に処理し、処理済みの頂点だけを通る長さ2の道の組から各閉路を1回ずつ数える。
`count_c4_per_edge` では両端が同じ多重辺をまとめ、本数を重みとして数える。
