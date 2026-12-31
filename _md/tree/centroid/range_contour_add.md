---
title: 木の距離区間加算・頂点値取得
documentation_of: //tree/centroid/range_contour_add.cpp
---

## 説明
重みなしの静的な木で、ある頂点からの距離が指定範囲にある全頂点に加算し、各頂点の現在の値を取得する。

## できること
頂点数を $N$、木の直径を $D$ とする。辺リストを渡す場合、辺数の 2 倍は `int` に収まるものとする。

- `RangeContourAdd(edges, values, int root = 0)`
  無向木の辺リスト `edges`（`vector<pair<int, int>>`）と各頂点の初期値 `values`（`vector<long long>`）から構築する。時間・領域は $O(N \log N)$
- `RangeContourAdd(g, values, int root = 0)`
  辺リストの代わりに隣接リスト `g`（`vector<vector<int>>`）から構築する。時間・領域は $O(N \log N)$
- `void add(int v, int l, int r, long long x)`
  頂点 `v` からの距離が `l` 以上 `r` 未満の全頂点に `x` を加える。`l >= r` なら何もしない。$O(\log^2 N)$。`l <= 0` かつ $r>D$ なら $O(1)$
- `long long get(int v) const`
  頂点 `v` の現在の値を返す。頂点値は `long long` に収まるものとする。$O(\log^2 N)$

## 使い方
頂点番号は 0-indexed とする。距離 $0$ は `v` 自身を含む。
`root` は重心分解の開始頂点を指定する。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
RangeContourAdd contour(edges, {10, 20, 30, 40});
contour.add(0, 1, 3, 5);
contour.add(2, 0, 2, -3);
long long a = contour.get(1);
long long b = contour.get(3);
```

この例では `a` は $22$、`b` は $45$ となる。

## 実装上の補足
重心木の子ごとに対応する枝の情報を持つ。各頂点には重心祖先までの距離を記録する。
各重心で全体と枝ごとに差分 BIT を持ち、加算元と同じ枝に対する重複分を打ち消す。

枝が 2 本なら全体用の BIT は不要で、片方の枝からの加算を反対側の BIT だけに記録する。
重心自身は両方の距離 $0$ の加算を受け取る。重心からの加算は距離 $0$ に一度だけ記録する。

各頂点の初期値は差分 BIT の先頭に置く。すべての頂点に足す値は別に記録し、`get` を呼んだときに加える。
