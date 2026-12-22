---
title: 弦グラフ判定、完全除去順序・誘導閉路の復元
documentation_of: //graph/subgraph/chordal_graph.cpp
---

## 説明
単純無向グラフが弦グラフかを判定する。
弦グラフなら完全除去順序（PEO）、そうでなければ長さ4以上の誘導閉路を返す。

## できること
頂点数を $N$、辺数を $M$ とする。

- `ChordalResult recognize_chordal(n, edges)`
  頂点数 `n` と辺の `pair<int, int>` 列を受け取り、弦グラフかを判定する。最悪 $O(N+M)$ 時間・領域
- `ChordalResult` の `chordal == true`
  `peo` は全頂点の順列。各頂点の、自分より後にある隣接頂点がクリークをなす
- `ChordalResult` の `chordal == false`
  `induced_cycle` は長さ4以上の誘導閉路。頂点の重複はなく、末尾と先頭を辺でつなぐ
- `ChordalColoringResult chordal_coloring(n, edges)`
  判定と最小彩色・最大クリークをまとめて求める。最悪 $O(N+M)$ 時間・領域
- `ChordalColoringResult` の `chordal == true`
  `color_count` は最小色数、`color[v]` は `0..color_count-1` の色番号。`max_clique` は最大クリークの頂点列で、長さは `color_count` と一致する
- `ChordalColoringResult` の `chordal == false`
  `induced_cycle` に誘導閉路を返す
- `ChordalIndependentSetResult chordal_independent_set(n, edges)`
  判定と最大独立集合・クリーク分割をまとめて求める。最悪 $O(N+M)$ 時間・領域
- `ChordalIndependentSetResult` の `chordal == true`
  `independent_set` は最大独立集合の元頂点番号列。`clique_partition` は全頂点を重複なく覆うクリーク列で、その個数は独立集合のサイズと一致する
- `ChordalIndependentSetResult` の `chordal == false`
  `induced_cycle` に誘導閉路を返す

## 使い方
頂点番号は `0..n-1` とし、自己ループ・重複辺を含めない。
辺数は $2M$ が `int` に収まる範囲とする。非連結グラフ・孤立点も扱う。

```cpp
auto result = recognize_chordal(n, edges);
if (result.chordal) {
    auto order = result.peo;
} else {
    auto cycle = result.induced_cycle;
}

auto result2 = chordal_independent_set(n, edges);
if (result2.chordal) {
    auto vertices = result2.independent_set;
    auto cliques = result2.clique_partition;
}
```

## 実装上の補足
CSR 隣接表と重み順の頂点列を使い、Maximum Cardinality Search で弦グラフを判定する。
誘導閉路は幅優先探索で復元し、彩色と独立集合は完全除去順序を使って貪欲に求める。
完全除去順序や誘導閉路、彩色、クリーク、独立集合、クリーク分割の選び方は一意とは限らない。
