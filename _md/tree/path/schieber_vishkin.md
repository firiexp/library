---
title: 最近共通祖先(Schieber-Vishkin法)
documentation_of: //tree/path/schieber_vishkin.cpp
---

## 説明
親配列または無向辺の列から根付き木を構築し、2 頂点の最近共通祖先（LCA）を求める。

## できること
頂点数を $N$ とする。

- `SchieberVishkinLCA(const vector<int>& parent)`
  親配列から構築する。根だけを `parent[root] = -1` とする。親の頂点番号は子より大きくてもよい。時間・領域 $O(N)$
- `SchieberVishkinLCA(int n, const vector<pair<int, int>>& edges, int root = 0)`
  頂点数 `n` の木の各辺を 1 回ずつ与え、`root` を根として構築する。辺の順序と端点の向きは任意。時間・領域 $O(N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(1)$

## 使い方
頂点番号は 0-indexed とする。

```cpp
SchieberVishkinLCA tree({-1, 0, 0, 1, 1, 2});
int a = tree.lca(3, 4); // 1
int b = tree.lca(3, 5); // 0

SchieberVishkinLCA other(4, { {0, 3}, {1, 2}, {3, 1} }, 3);
int c = other.lca(1, 2); // 1
```

2 頂点間の距離が必要な場合は `LCA` を使う。

## 実装上の補足
親の頂点番号が常に子より小さい親配列では、隣接リストを作らずに前処理する。それ以外の入力では根から幅優先順に頂点を並べ、同じラベルの頂点のうち先に訪れた方を祖先と判定する。
