---
title: 最大独立集合(Maximum Independent Set)
documentation_of: //graph/subgraph/independentset.cpp
---

## 説明
64頂点以下の無向グラフで最大独立集合を求める。

## できること
頂点数を $V$ とし、頂点 $i$ にビット `1ull << i` を対応させる。`ull` は `unsigned long long` の別名とする。

- `IndependentSet graph(n)`
  辺のない `n` 頂点のグラフを作る。$0\le n\le64$。$O(V)$
- `void add_edge(int u, int v)`
  異なる2頂点 `u`、`v` の間に無向辺を追加する。$O(1)$
- `pair<int, ull> maximum_independent_set() const`
  最大独立集合の頂点数とビットマスクを返す。同じサイズならマスクが最大のものを選ぶ。頂点数が0なら `{0, 0}` を返す。$\varphi=(1+\sqrt{5})/2$ とすると、最悪 $O(\varphi^V)$ 時間・$O(V)$ 領域

## 使い方
辺を追加した後も繰り返し呼び出せる。次の例では、1回目は頂点集合 $\{1,2\}$ を表す `{2, 6}`、2回目は $\{0,2\}$ を表す `{2, 5}` が返る。

```cpp
IndependentSet graph(3);
graph.add_edge(0, 1);
auto a = graph.maximum_independent_set();
graph.add_edge(1, 2);
auto b = graph.maximum_independent_set();
```

## 実装上の補足
連結成分ごとに候補をクリークに分ける。各クリークから選べるのは高々1頂点なので、クリーク数は追加できる頂点数の上界になる。同じサイズで最良解を更新できるか調べるときは、各クリークで番号が最大の頂点を選んだマスクを上界に使う。

クリーク内で番号が最大の頂点が外の候補と隣接しなければ、その頂点を選んでよい。同じクリークの別の頂点と入れ替えても独立性とサイズを保てて、マスクは大きくなる。

孤立点は分岐せずに選ぶ。分岐する頂点を選ぶと候補は少なくとも2個、選ばないと1個減る。残りの候補数を $k$ とすると、探索時間は $T(k)\le T(k-1)+T(k-2)+O(k)$ を満たす。再帰は頂点を選ぶ側だけで、深さは最大 $\lfloor V/2\rfloor+1$。各段で頂点順を格納する64バイトの配列と定数個の整数を使う。
