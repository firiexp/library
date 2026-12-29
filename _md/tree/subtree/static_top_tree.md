---
title: 1点更新付き木DP(Static Top Tree)
documentation_of: //tree/subtree/static_top_tree.cpp
---

## 説明
根と辺を固定した木で、1頂点の値を変更した後の木全体の DP を求める。

## できること
頂点数を $N \ge 1$ とし、`TreeDP` の各演算は $O(1)$ とする。

- `StaticTopTree<TreeDP> tree(hld, values)`
  1本の根付き木を HL 分解した `HeavyLightDecomposition hld` と、頂点番号順に並べた $N$ 個の初期値 `values` から構築する。時間・領域ともに $O(N)$
- `void set(int v, Value x)`
  頂点 `v` の値を `x` に更新する。$O(\log N)$
- `const Path &all_query() const`
  根から始まるパスとその枝に木全体をまとめた `Path` を返す。$O(1)$

## 使い方
`TreeDP` に頂点値の型 `Value`、パスとそこから分かれる枝をまとめた型 `Path`、同じ親に集まる枝の型 `Point` を定義する。
各頂点では、部分木の頂点数が最大の子へパスを延ばし、それ以外の子の部分木を枝として扱う。どの子へパスを延ばしても同じ木 DP の答えが得られるように、次の5つの演算を `static` メンバ関数として定義する。

- `Path vertex(Value x)` は値 `x` の頂点だけのパスを作る。
- `Path add_vertex(Point branches, Value x)` は値 `x` の頂点に `branches` を付け、パスを作る。
- `Point add_edge(Path child)` は子の部分木全体を表す `child` を、親から見た1本の枝に変換する。
- `Point rake(Point a, Point b)` は同じ親に集まる枝をまとめる。結合則と交換則を満たすようにする。
- `Path compress(Path upper, Path lower)` は根に近い `upper` の下端に `lower` の上端をつなぐ。結合則を満たすようにする。

## 例
根から好きな頂点までのパスで、頂点値の和の最大値を求める。`spine` はパスの上端から下端までの和、`best` は上端から出発して途中の頂点や枝の中で終わってよいときの最大値を表す。

```cpp
struct MaxRootPath {
    using Value = long long;
    using Point = long long;
    struct Path { long long spine, best; };

    static Path vertex(Value x) { return {x, x}; }
    static Path add_vertex(Point branches, Value x) {
        return {x, x + max(0LL, branches)};
    }
    static Point add_edge(Path child) { return child.best; }
    static Point rake(Point a, Point b) { return max(a, b); }
    static Path compress(Path upper, Path lower) {
        return {upper.spine + lower.spine, max(upper.best, upper.spine + lower.best)};
    }
};

HeavyLightDecomposition hld(5);
hld.add_edge(0, 1);
hld.add_edge(0, 2);
hld.add_edge(0, 3);
hld.add_edge(1, 4);
hld.build();
StaticTopTree<MaxRootPath> tree(hld, {2, 3, 6, 1, 5});
auto before = tree.all_query().best;  // 10 (0 -> 1 -> 4)
tree.set(2, 11);
auto after = tree.all_query().best;   // 13 (0 -> 2)
```

## 実装上の補足
パスの結合結果と枝の結合結果を別々の配列に持つ。子のパスを1本の枝に変換する `add_edge` はその枝を使うときに呼ぶ。HL 分解でできたパスが $K$ 本なら、`Path` を $2N-K$ 個、`Point` を高々 $K-1$ 個保存する。$2N-K$ は `int` に収まる必要がある。

パス上の各頂点の重みは、そこから分かれる枝の頂点数の合計に自身の分を足した値とする。同じ親に集まる枝をまとめるときは、各枝の頂点数を重みとする。
重みと同じ長さの区間を順に並べ、区間の中点の2倍を同じ桁数の2進数で表す。上位のビットが長く一致する隣同士から結合する。

重みの総和を $W$ とする。中点の2倍はすべて $[0,2W)$ にあり、重み $w$ の区間に対応する値は他のどの値とも $w$ 以上離れている。結合するたびに上位の共通ビット数が減るため、この区間を含む結合の回数は $O(1+\log(W/w))$ となる。更新で枝から親のパスへ移るたびに部分木の大きさは2倍以上になる。各段階の重みの比を掛けた値は高々 $N$ なので、結合回数の合計は $O(\log N)$ となる。
