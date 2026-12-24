---
title: 木の最近傍有効頂点
documentation_of: //tree/centroid/nearest_active_vertex.cpp
---
## 説明
固定された重みなし木で、頂点の有効・無効を切り替えながら、指定頂点から最も近い有効頂点を求める。
距離が同じなら頂点番号が最小のものを返す。

## できること
頂点数を $N$ とする。

- `NearestActiveVertex nearest(g)`
  隣接リスト `g` の木を前処理する。すべての頂点は初期状態で無効。時間・領域ともに $O(N)$。
- `void set_active(int v, bool enabled)`
  頂点 `v` を有効または無効にする。同じ状態の再指定は何もしない。最悪 $O(\log N)$、状態が変わらなければ $O(1)$。
- `pair<int, int> nearest(int v) const`
  最近傍の有効頂点までの距離と、その元頂点番号を返す。有効頂点がなければ `{-1, -1}`。時間 $O(\log N)$。

## 使い方
入力は連結な無向木とし、各辺を両端の隣接リストに1回ずつ入れる。辺重みはすべて1、頂点番号は $[0,N)$ とする。
辺の変更や、重み付き木は扱わない。

```cpp
vector<vector<int>> g{ {1}, {0, 2}, {1}};
NearestActiveVertex active(g);
active.set_active(0, true);
active.set_active(2, true);
auto result = active.nearest(1);
active.set_active(0, false);
```

この例の `result` は距離1・頂点0となる。頂点0を無効にした後は、頂点1の最近傍は頂点2になる。
クエリ頂点自身が有効なら距離0でその頂点を返す。

## 実装上の補足
HL 分解で得たパスを `StaticTopTree` で管理し、各区間の端点ごとに、枝も含めて最も近い有効頂点を記録する。
葉が多いときは同じ頂点につながる葉をまとめ、`FastSet` で組ごとに有効な葉の最小番号を求める。
まとめた葉 `v` が無効なら、隣の頂点で求めた答えを再利用し、距離に1を足す。答えを内部に記録するため、同じインスタンスへの並列なクエリ呼び出しには同期が必要。
