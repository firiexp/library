---
title: 部分永続UnionFind
documentation_of: //datastructure/unionfind/partially_persistent_unionfind.cpp
---

## 説明
グラフに辺を追加しながら、過去の連結成分を調べる。更新は常に最新の状態に対して行う。

## できること
頂点数を $N$ とする。頂点番号は $0$ 以上 $N$ 未満とする。履歴を含む使用領域は $O(N)$。

時刻 `0` は初期状態、時刻 `t` は最初の `t` 回の `unite` を終えた状態を表す。`t` には `0` から現在時刻までの整数を指定する。

- `PartiallyPersistentUnionFind uf(n)`
  `n` 頂点をそれぞれ独立した連結成分として作る。`n >= 0` が必要。$O(N)$
- `int unite(int u, int v)`
  `u` と `v` の連結成分を併合し、新しい時刻を返す。すでに連結でも時刻は 1 進む。呼び出し回数は合計で `INT_MAX` 回まで。償却 $O(\log N)$
- `int root(int t, int v) const`
  時刻 `t` に `v` が属する連結成分の代表頂点を返す。$O(\log N)$
- `bool same(int t, int u, int v) const`
  時刻 `t` に `u` と `v` が連結なら `true` を返す。$O(\log N)$
- `int size(int t, int v) const`
  時刻 `t` に `v` が属する連結成分の頂点数を返す。$O(\log N)$
- `int same_time(int u, int v) const`
  `u` と `v` が初めて連結になった時刻を返す。同じ頂点なら `0`、現在も連結でなければ `-1` を返す。$O(\log N)$

## 使い方
```cpp
PartiallyPersistentUnionFind uf(3);
int t = uf.unite(0, 1);
uf.unite(1, 2);
uf.size(t, 1);      // 2
uf.same(t, 0, 2);   // false
uf.same_time(0, 2); // 2
```

## 実装上の補足
各代表頂点に対し、最初の併合では時刻だけを記録する。2 回目以降は時刻と併合後の頂点数を共通の配列に記録する。代表頂点ごとに配列の一部をブロックとして割り当て、埋まるたびに倍の長さのブロックを追加する。

`size` は新しい順にブロックをたどり、該当するブロック内で二分探索する。探索範囲が広いときは、両端の時刻から最初に調べる位置を補間する。
