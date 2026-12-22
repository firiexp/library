---
title: 区間を併合する Union-Find
documentation_of: //datastructure/unionfind/range_parallel_unionfind.cpp
---

## 説明
長さ $k$ の2区間について、対応する頂点 $(a+i,b+i)$ をまとめて同じ集合にする。
同じ対応を繰り返し処理するときは、併合済みの区間を飛ばす。

## できること
頂点数を $N$、区間併合の回数を $Q$、頂点用の表を含めて実際に作った表の段数を $H$ とする。
区間併合の処理量に応じて、長さ $1,4,16,\ldots$ の順に表を追加する。$H$ は最大 $O(\log N)$ で、全体の領域は $O(NH)$。

- `RangeParallelUnionFind uf(n)`
  頂点 $0,1,\ldots,n-1$ をそれぞれ独立した集合にする。時間・領域 $O(N)$
- `MergeResult unite(int a, int b)`
  2 頂点の集合を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(a), -1}`。条件式では併合したときだけ真になる。償却 $O(\alpha(N))$
- `int unite_range(int a, int b, int k)`
  $0\leq i<k$ のすべての頂点対 $(a+i,b+i)$ を併合し、新たに成立した成分の併合数を返す。$Q$ 回の合計で $O((NH+Q)\alpha(N))$
- `int unite_range(int a, int b, int k, F on_merge)`
  異なる成分を併合する直前に `on_merge(keep, absorbed)` を呼び、併合数を返す。引数は併合前の代表元で、`keep` が併合後の代表元になる。callback の処理を除き、$Q$ 回の合計で $O((NH+Q)\alpha(N))$
- `int root(int v)` / `bool same(int a, int b)`
  代表元の取得と、同じ集合に属するかの判定を行う。償却 $O(\alpha(N))$
- `int size(int v)` / `int count() const`
  頂点 `v` の成分の頂点数と、全体の成分数を返す。`size` は償却 $O(\alpha(N))$、`count` は $O(1)$

## 使い方
$0\leq k\leq n$、$0\leq a,b\leq n-k$ とする。区間が重なっていてもよい。
callback は2個の `int` を受け取り、成分ごとの値を更新する。どの順で呼ばれてもよいように書き、callback 内ではこの UnionFind の成分を併合しない。
$N>0$ のとき、callback の呼び出し回数は全体で高々 $N-1$ 回。

```cpp
RangeParallelUnionFind uf(4);
vector<long long> component_sum{1, 2, 3, 4};
if (auto r = uf.unite(0, 1)) {
    component_sum[r.keep] += component_sum[r.absorbed];
}
uf.unite_range(0, 2, 2, [&](int keep, int absorbed) {
    component_sum[keep] += component_sum[absorbed];
});
```

## 実装上の補足
区間長ごとに Union-Find を持ち、併合した区間を4つに分けて下の段に渡す。
開始位置の差の最大公約数を周期の候補とし、成分の並びがその周期で繰り返すことを確認した範囲を飛ばす。
