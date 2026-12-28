---
title: 永続セグメント木
documentation_of: //datastructure/segmenttree/persistent_segtree.cpp
---

## 説明
任意のバージョンから1点を更新し、新しいバージョンを作る。更新前のバージョンを含め、どのバージョンの区間積も求められる。

`Cursor` は1つのバージョンの区間を指す。複数のバージョンで同じ区間を二分しながら、区間積の差を使って探索できる。

## できること
配列の長さを $N$ とし、`M` の各演算は $O(1)$ とする。
`t` はバージョン番号、`k` は0から数えた要素の位置を表す。

- `PersistentSegmentTree<M> seg(n)`
  全要素が単位元の列を初期バージョン `0` として作る。時間・領域ともに $O(1)$
- `PersistentSegmentTree<M> seg(values, node_count = 0)`
  配列からバージョン `0` を作る。`node_count` を指定すると、更新用の領域も事前確保する。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void reserve(size_t node_count)`
  二分木として数えたノード数 `node_count` をもとに、更新用の領域を確保する。再確保する場合は格納済みの内部ノードと葉の要素の総数を $P$ として $O(P)$、それ以外は $O(1)$
- `int set(int t, int k, const T &x)`
  バージョン `t` を元に、位置 `k` の値を `x` に置き換えた新しいバージョンを作り、その番号を返す。償却時間・追加領域ともに $O(\log N)$
- `int add(int t, int k, const T &x)`
  バージョン `t` を元に、位置 `k` の値 `old` を `M::f(old, x)` に置き換えた新しいバージョンを作り、その番号を返す。償却時間・追加領域ともに $O(\log N)$
- `T query(int t, int l, int r) const`
  バージョン `t` に対して半開区間 $[l, r)$ と $[0, N)$ の共通部分の積を返す。空区間なら単位元を返す。$O(\log N)$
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
  `cur` が指す長さ2以上の区間を前半 `low` と後半 `high` に二分する。長さが奇数なら後半が1要素長い。$O(1)$
- `T cur.all_query() const` / `pair<int, int> cur.range() const`
  現在の区間の積 / 半開区間の両端を返す。$O(1)$
- `bool cur.empty() const` / `bool cur.is_leaf() const` / `int cur.index() const`
  区間が空か / 長さ1か / 葉の位置を返す。`index()` は葉でのみ使う。$O(1)$

## 使い方
`M` に `T`、二項演算 `f`、単位元 `e` を定義する。`T` はコピーと代入ができる型を使う。非可換モノイドも使える。
`set`、`add`、`query`、`all_query`、`get`、`search_right`、`search_left` はバージョン番号を省略すると最新のバージョンを使う。`seg[k]` は最新のバージョンの値を返す。
配列が空のときも、`set` と `add` は空の配列を新しいバージョンとして追加する。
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
long long sum = seg.query(t, 0, 3);  // 5
```

Cursor の応用例は[Cursorによる区間内順位検索](../../guides/persistent_segtree_cursor.html)を参照。

$N \ge 1$ で点更新を $Q$ 回行うとき、次の値を `node_count` に指定すると再確保を避けられる。初期構築分 $B$ は、配列から作る場合は $2N-1$、長さだけを指定する場合は $1$ とする。

$$
B + Q(\lceil\log_2 N\rceil + 1)
$$

## 実装上の補足
二分木の2段を4分木の1段にまとめ、葉には最大4要素を格納する。点更新では根から葉までの経路だけを複製する。
1回の更新で複製する内部ノード数は一定なので、各バージョンの根の位置をバージョン番号から計算できる。
配列が3要素以下なら、葉の要素数を使って位置を求める。
`Cursor` は `set`・`add`・`reserve` による再確保後も有効だが、参照先の木を破棄・移動・交換すると無効になる。
