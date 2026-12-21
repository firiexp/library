---
title: 木の距離区間加算・頂点値取得
documentation_of: //tree/centroid/range_contour_add.cpp
---

## 説明
重みなしの静的な木で、ある頂点からの距離が指定範囲にある全頂点に加算し、各頂点の現在の値を取得する。

## できること
頂点数を $N$ とする。

- `RangeContourAdd contour(edges, values)`
  無向木の辺リスト `edges`（`vector<pair<int, int>>`）と各頂点の初期値 `values`（`vector<long long>`）から構築する。時間・領域は $O(N \log N)$
- `RangeContourAdd contour(g, values)`
  辺リストの代わりに隣接リスト `g`（`vector<vector<int>>`）から構築する。時間・領域は $O(N \log N)$
- `void add(int v, int l, int r, long long x)`
  頂点 `v` からの距離が `l` 以上 `r` 未満の全頂点に `x` を加える。$O(\log^2 N)$
- `long long get(int v) const`
  頂点 `v` の現在の値を返す。頂点値は `long long` に収まるものとする。$O(\log^2 N)$

## 使い方
頂点番号は 0-indexed とする。距離 $0$ は `v` 自身を含み、`l >= r` のときは何もしない。
どちらのコンストラクタも第3引数に重心分解の開始頂点を指定できる。省略時は `0` から始める。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
RangeContourAdd contour(edges, {10, 20, 30, 40});
contour.add(0, 1, 3, 5);
contour.add(2, 0, 2, -3);
long long a = contour.get(1);  // 22
long long b = contour.get(3);  // 45
```

## 実装上の補足
重心分解の途中で各頂点から重心までの距離と枝を記録する。
各重心で全体と枝ごとに差分 BIT を持ち、加算元と同じ枝に対する重複分を打ち消す。

枝が2本なら全体用の BIT は不要で、片方の枝からの加算を反対側の BIT だけに記録する。
重心自身は両方の距離 $0$ の加算を受け取る。重心からの加算は距離 $0$ に一度だけ記録する。

差分 BIT の先頭要素を読むのは距離 $0$ の頂点だけなので、各頂点の初期値もそこに置く。
