---
title: 二部グラフの最大マッチングの辺分類
documentation_of: //graph/matching/bipartite_maximum_matching_edges.cpp
---

## 説明
二部グラフの各入力辺が最大マッチングに必須か、選択可能か、使用不能かを分類する。
左右の頂点数が異なる場合や、完全マッチングが存在しない場合も扱う。
多重辺は入力位置ごとに別の辺として扱う。

## できること
左右の頂点数を $L,R$、入力辺数を $M$ とする。

- `pair<int, vector<int>> bipartite_maximum_matching_edges(int l, int r, const vector<pair<int, int>>& edges)`
  最大マッチングの本数と、入力順の辺分類を返す。
  時間 $O((L+R+M)\sqrt{L+R})$、返り値を含む追加領域 $O(L+R+M)$。

各辺の分類は次の値を取る。

- `0` : 使用不能。どの最大マッチングにも含まれない。
- `1` : 選択可能。一部の最大マッチングに含まれる。
- `2` : 必須。すべての最大マッチングに含まれる。

## 使い方
`edges[i] = {u, v}` は左側の頂点 `u` と右側の頂点 `v` を結ぶ。
`l, r` は非負、頂点番号はそれぞれ $[0,L)$、$[0,R)$ とする。
孤立点があっても分類できる。辺がなければ `{0, 空配列}` を返す。

```cpp
vector<pair<int, int>> edges{ {0, 0}, {1, 0}, {2, 1}};
auto [size, types] = bipartite_maximum_matching_edges(3, 2, edges);
bool required = types[2] == 2;
```

完全マッチングの存在は `l == r && size == l` で判定する。
存在する場合、`types` は完全マッチングについての分類にもなる。

## 実装上の補足
Hopcroft-Karp 法で最大マッチングを1つ求めた後、採用辺の端点対を縮約して強連結成分分解と未マッチ頂点からの到達判定を行い、交互閉路・交互路による入れ替え可否を判定する。
マッチング後の処理は時間・領域 $O(L+R+M)$。
Hopcroft-Karp 法では増加路を再帰 DFS で探すため、増加路が長いと呼び出しスタックが深くなる。強連結成分分解には反復 DFS を使う。
