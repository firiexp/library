---
title: 有向グラフの一括到達判定
documentation_of: //graph/directed/offline_reachability.cpp
---

## 説明
有向グラフで、指定した各頂点対について始点から終点に到達できるかをまとめて求める。
強連結成分を縮約し、成分番号の範囲から答えが分かるクエリを先に処理する。

## できること
頂点数を $V$、辺数を $E$、クエリ数を $Q$ とする。
残ったクエリの始点を含む成分数と終点を含む成分数のうち、小さい方を $K$ とする。
縮約グラフの頂点を貪欲に有向パスに分けたときの本数を $P$ とする。

- `vector<char> offline_reachability(n, edges, queries)`
  `queries` の各 `(s, t)` について、到達可能なら `1`、不可能なら `0` を入力順に返す。
  時間は $K=0$ なら $O(V+E+Q)$、それ以外は $O((V+E)\min(P,\lceil K/64\rceil)+Q)$。領域は $O(V+E+Q)$

## 使い方
頂点番号は `0` 以上 `n` 未満。`edges` と `queries` は `vector<pair<int, int>>` で渡す。どちらも要素数は `INT_MAX` 以下とする。
長さ0の経路を認めるので、同じ頂点への答えは `1` となる。
自己ループ・多重辺・非連結グラフに対応する。`n == 0` なら辺とクエリも空とする。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2} };
vector<pair<int, int>> queries = { {0, 2}, {2, 0} };
vector<char> ans = offline_reachability(3, edges, queries);  // {1, 0}
```

## 実装上の補足
パスが少ないときは、各パス上で最初に到達できる成分を動的計画法で求める。
それ以外は、始点と終点のうち成分の種類が少ない側から64成分または256成分ずつビット列で伝播する。
