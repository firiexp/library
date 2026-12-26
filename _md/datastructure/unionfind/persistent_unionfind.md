---
title: 完全永続UnionFind(Fully Persistent Union Find)
documentation_of: //datastructure/unionfind/persistent_unionfind.cpp
---

## 説明
集合を併合するたびに新しいバージョンを作る Union-Find。任意のバージョンを参照でき、同じバージョンから複数の分岐を作れる。

## できること
頂点数を $N$ とする。頂点番号とバージョン番号は $0$ 始まりで、バージョン番号 `t` を省略すると最新のバージョンを使う。

- `PersistentUnionFind uf(n)`
  $N$ 個の頂点をそれぞれ別の集合に入れ、バージョン $0$ を作る。$O(1)$
- `uf.versions()`
  保持しているバージョン数を返す。$O(1)$
- `uf.latest_version()`
  最新のバージョン番号を返す。$O(1)$
- `uf.count(t)` / `uf.count()`
  集合の個数を返す。$O(1)$
- `uf.root(t, v)` / `uf.root(v)`
  頂点 `v` が属する集合の代表元を返す。$O(\log^2 N)$
- `uf.same(t, u, v)` / `uf.same(u, v)`
  頂点 `u` と `v` が同じ集合に属するかを返す。$O(\log^2 N)$
- `uf.size(t, v)` / `uf.size(v)`
  頂点 `v` が属する集合の頂点数を返す。$O(\log^2 N)$
- `uf.copy_version(t)`
  バージョン `t` と同じ状態の新しいバージョンを末尾に追加し、その番号を返す。償却 $O(1)$
- `uf.unite(t, u, v)` / `uf.unite(u, v)`
  バージョン `t` から、頂点 `u` と `v` が属する集合を併合したバージョンを作り、その番号を返す。すでに同じ集合なら、同じ状態の新しいバージョンを追加する。償却 $O(\log^2 N)$

## 使い方
併合したかどうかは元のバージョンと新しいバージョンの `count` を比べて調べる。
次の例では `v1` から 2 通りに分岐し、それぞれのバージョンで頂点 $0$ と $2$ の連結性を調べる。

```cpp
PersistentUnionFind uf(4);
int v1 = uf.unite(0, 0, 1);
int v2 = uf.unite(v1, 1, 2);
int v3 = uf.unite(v1, 2, 3);
bool connected2 = uf.same(v2, 0, 2);  // true
bool connected3 = uf.same(v3, 0, 2);  // false
```

## 実装上の補足
親と集合の大きさを 8 分木の永続配列で管理する。併合が続いた分岐の 1 つには部分永続 Union-Find を使い、そこから分岐した変更だけを永続配列に保存する。
$N=0$ では `unite(t, 0, 0)` でバージョン `t` を複製できる。
