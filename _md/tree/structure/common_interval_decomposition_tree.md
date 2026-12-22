---
title: 順列の共通区間分解木
documentation_of: //tree/structure/common_interval_decomposition_tree.cpp
---

## 説明
順列の部分区間のうち、値の集合が連続する整数からなるものを共通区間と呼ぶ。
他の共通区間と交わるときに必ず一方が他方を含むものを強共通区間と呼ぶ。
各強共通区間を頂点とし、その区間を真に含む最小の強共通区間を親とする。この木を順列の共通区間分解木と呼ぶ。

例えば順列 `{1, 3, 0, 2, 4, 5}` の先頭の4項は値 $0$ から $3$ を含む強共通区間である。順列全体を表す根 $[0,6)$ の子は、位置の区間 $[0,4)$、$[4,5)$、$[5,6)$ に対応する。

## できること
順列 `p`（`vector<int>`）の長さを $N$、`unsigned` のビット数を $W$ とする。32 ビットの `int` では $N \le 2^{30}$ が必要。

- `CommonIntervalDecompositionTree tree(p)`
  $0$ から $N-1$ の整数を並べた順列 `p` から分解木を構築する。最上位ビットの位置を定数時間で求める場合は $O(N)$、1 ビットずつ調べる場合は $O(NW)$。領域 $O(N)$
- `int root`
  根の頂点番号。空の順列では `-1`。
- `nodes[v]`
  頂点 `v` の位置の区間 `[l, r)` と値域 `[mn, mx)` を持つ。`parent` は親の頂点番号で、根では `-1`。`degree` は子の数。
- `graph_detail::BlockList<int>::Row children(int v) const`
  子の頂点番号を読み取り専用の範囲として返す。子は区間の左端が小さい順に並ぶ。`size()`、`empty()`、`begin()`、`end()`、`[]` を使える。$O(1)$

`nodes[v].type` は頂点の種類を表す。

- `tree.Leaf` は長さ $1$ の共通区間を表す。
- `tree.JoinAsc` と `tree.JoinDesc` では、子の値域がそれぞれ昇順、降順に並ぶ。連続する子をいくつ選んでも、その和集合は共通区間になる。
- `tree.Cut` で複数の子の和集合が共通区間になるのは、すべての子を選んだときに限る。

## 使い方
旧メンバ `nodes[v].children` は廃止した。子を列挙するときは `tree.children(v)` を使う。
返された範囲は元の木の配列を参照する。

共通区間を数えるには、各区間をそれを含む最小の頂点で数える。子が $k$ 個ある Join 頂点では、連続する $2$ 個以上の子の選び方が $k(k-1)/2$ 通りある。

```cpp
CommonIntervalDecompositionTree tree({1, 3, 0, 2, 4, 5});
long long count = 0;
for (const auto &node : tree.nodes) {
    if (node.type == tree.JoinAsc || node.type == tree.JoinDesc) {
        long long k = node.degree;
        count += k * (k - 1) / 2;
    } else {
        ++count;
    }
}  // count == 10
```

## 実装上の補足
逆順列の区間最小値と区間最大値を [StaticRangeMinimum](../../datastructure/static_range/static_range_minimum.cpp.html) で求める。
左端の候補と、右端をさらに伸ばす必要がある位置を別々のスタックで管理する。
構築後は根の候補を入れていた配列に子の頂点番号をまとめて格納する。
