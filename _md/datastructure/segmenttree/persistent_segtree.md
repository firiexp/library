---
title: 永続セグメント木
documentation_of: //datastructure/segmenttree/persistent_segtree.cpp
---

## 説明
点更新ごとに新しいバージョンを作り、任意の過去のバージョンの区間積を求める。
更新前のバージョンはそのまま残る。

Cursor はあるバージョンのセグメント木で、現在見ているノードとその区間を表す。
その区間の積を読み取ったり、左右の子を指す Cursor を取得したりできる。
複数のバージョンを同時にたどり、区間積の差などを見て探索する用途に使う。

## できること
要素数を $N$ とする。

- `PersistentSegmentTree<M> seg(n)`
  全要素が単位元の列を初期バージョン `0` として作る。時間・領域ともに $O(1)$
- `PersistentSegmentTree<M> seg(values, node_count = 0)`
  配列からバージョン `0` を作る。`node_count` を指定すると、初期構築分を含めてノード領域を事前確保する。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void reserve(size_t node_count)`
  ノード配列を `node_count` 個分以上事前確保する。再確保する場合は現在のノード数を $P$ として $O(P)$、それ以外は $O(1)$
- `int set(int t, int k, const T &x)`
  バージョン `t` を元に、位置 `k` の値を `x` に置き換えた新しいバージョンを作り、その番号を返す。償却時間と追加ノード数はともに $O(\log N)$
- `int add(int t, int k, const T &x)`
  バージョン `t` を元に、位置 `k` の値 `old` を `M::f(old, x)` に置き換えた新しいバージョンを作り、その番号を返す。償却時間と追加ノード数はともに $O(\log N)$
- `T query(int t, int l, int r) const`
  バージョン `t` に対して半開区間 `[l, r)` の積を返す。空区間なら単位元を返す。$O(\log N)$
- `T all_query(int t) const`
  バージョン `t` の配列全体の積を返す。$O(1)$
- `T get(int t, int k) const`
  バージョン `t` の位置 `k` の値を返す。配列長が $0$ なら単位元を返す。$O(\log N)$
- `int search_right(int t, int l, F cond) const`
  バージョン `t` で `cond(query(t, l, r))` を満たす最大の `r` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int search_left(int t, int r, F cond) const`
  バージョン `t` で `cond(query(t, l, r))` を満たす最小の `l` を返す。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int latest_version() const` / `int versions() const`
  最新のバージョン番号 / 保持しているバージョン数を返す。$O(1)$
- `Cursor root_cursor(int t) const`
  バージョン `t` の全区間を表す読み取り専用 Cursor を返す。省略時は最新のバージョン。$O(1)$
- `Children split(const Cursor &cur) const`
  空でも葉でもない Cursor を、前半 `low` と後半 `high` に分ける。$O(1)$
- `T cur.all_query() const` / `pair<int, int> cur.range() const`
  現在区間の積のコピー / 半開区間の両端を返す。$O(1)$
- `bool cur.empty() const` / `bool cur.is_leaf() const` / `int cur.index() const`
  区間が空か / 長さ1か / 葉の位置を返す。`index()` は葉でのみ使う。$O(1)$

## 使い方
`M` に `T`、二項演算 `f`、単位元 `e` を定義する。`T` はコピーと代入ができる型を使う。非可換モノイドも使える。
`set`、`add`、`query`、`all_query`、`get`、`search_right`、`search_left` はバージョン番号を省略すると最新のバージョンを使う。`seg[k]` は最新のバージョンの値を返す。
境界探索の `cond` は単位元で `true` とし、区間を伸ばすと `true` から `false` への変化が高々1回になるものを使う。

整数の加算なら次のように定義する。

```cpp
struct Monoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

PersistentSegmentTree<Monoid> seg(3);
int t = seg.set(0, 1, 5);
long long sum = seg.query(t, 0, 3);
```

Cursor の応用例は[Cursorによる区間内順位検索](../../guides/persistent_segtree_cursor.html)を参照。

配列から構築して点更新を $Q$ 回行う場合、ノード数は最大 $2N - 1 + Q(\lceil\log_2 N\rceil + 1)$ 個（$N \ge 1$）になる。構築時の `node_count` や `reserve` に渡すと再確保を避けられる。

## 実装上の補足
点更新では根から葉までの経路を複製する。
区間積は左右の境界を並行してたどり、サイズ指定で構築した木では未更新の部分木に入ると探索を打ち切る。
Cursor はノード番号で参照するため、`set`・`add`・`reserve` による内部配列の再確保後も有効だが、参照先の木を破棄・move・swap すると無効になる。
