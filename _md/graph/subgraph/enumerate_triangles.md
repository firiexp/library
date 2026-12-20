---
title: 無向グラフの三角形列挙
documentation_of: //graph/subgraph/enumerate_triangles.cpp
---

## 説明
単純無向グラフの三角形を重複なく列挙する。

## できること
頂点数を $N$、辺数を $M$ とし、callback の処理は $O(1)$ とする。

- `enumerate_triangles(n, edges, callback)`：各三角形について `callback(a,b,c)` をちょうど1回呼ぶ。元の頂点番号で `a < b < c` を満たし、列挙全体の順序は不問。時間 $O(N+M\sqrt M)$、入力と結果を除く作業領域 $O(N+M)$

## 使い方
`edges`（`vector<pair<int, int>>`）には各無向辺を1回だけ渡す。頂点番号は `0..n-1` とする。

```cpp
long long count = 0;
enumerate_triangles(n, edges, [&](int a, int b, int c) {
    ++count;
});
```

## 実装上の補足
次数の小さい頂点を含む三角形は、辺を `(次数, 頂点番号)` の昇順に向けて長さ2のパスから探す。
次数の大きい頂点だけからなる三角形は、隣接先を表すビット列の積集合から求める。
