---
title: 区間を併合する Union-Find
documentation_of: //datastructure/unionfind/range_parallel_unionfind.cpp
---

## 説明
長さ $k$ の2区間について、対応する頂点 $(a+i,b+i)$ をまとめて同じ集合にする。
階層ごとに併合済みの区間を記録し、同じ対応を繰り返し処理する手間を省く。

## できること
頂点数を $N$、区間併合の回数を $Q$ とする。

- `RangeParallelUnionFind uf(n)`
  頂点 $0,1,\ldots,n-1$ を、それぞれ独立した集合として構築する。$O(N\log N)$
- `MergeResult unite(int a, int b)`
  2 頂点の集合を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(a), -1}`。条件式では併合したときだけ真になる。償却 $O(\alpha(N))$
- `int unite_range(int a, int b, int k)`
  $0\leq i<k$ のすべての頂点対 $(a+i,b+i)$ を併合し、新たに成立した成分の併合数を返す。$Q$ 回全体で償却 $O((N\log N+Q)\alpha(N))$
- `int unite_range(int a, int b, int k, F on_merge)`
  異なる頂点成分を併合する直前に `on_merge(keep, absorbed)` を呼ぶ。引数は併合前の代表元で、`keep` が併合後の代表元になる。callback を除き、$Q$ 回全体で償却 $O((N\log N+Q)\alpha(N))$
- `int root(int v)` / `bool same(int a, int b)`
  代表元の取得と、同じ集合に属するかの判定を行う。償却 $O(\alpha(N))$
- `int size(int v)` / `int count() const`
  頂点 `v` の成分の頂点数と、全体の成分数を返す。`size` は償却 $O(\alpha(N))$、`count` は $O(1)$

## 使い方
$0\leq k\leq n$、$0\leq a,b\leq n-k$ とする。区間が重なっていてもよい。
callback で成分ごとの値を更新できる。callback 内では、この UnionFind の新たな併合は行わない。

```cpp
RangeParallelUnionFind uf(4);
vector<long long> component_sum{1, 2, 3, 4};
if (auto r = uf.unite(0, 1)) {  // r.keep == 0, r.absorbed == 1
    component_sum[r.keep] += component_sum[r.absorbed];
}
uf.unite_range(0, 2, 2, [&](int keep, int absorbed) {
    component_sum[keep] += component_sum[absorbed];
});
```

## 実装上の補足
保持領域は $O(N\log N)$。callback の呼び出し総数は高々 $N-1$ 回。
