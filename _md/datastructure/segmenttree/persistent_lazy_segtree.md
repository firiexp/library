---
title: 区間作用と区間コピー（永続遅延セグメント木）
documentation_of: //datastructure/segmenttree/persistent_lazy_segtree.cpp
---

## 説明
過去のバージョンから区間更新した列や、別のバージョンの区間をコピーした列を作る。
更新前の列を保持し、任意のバージョンの区間積を求められる。

## できること
要素数を $N$、集約値を保存するノードの個数を $P$ とする。
バージョン番号 `t` を省くと最新のバージョンを使う。`copy_range` で省けるのはコピー先の `dst`。

- `PersistentLazySegmentTree<M> seg(n)`
  各要素が `M::e()` の長さ `n` の配列をバージョン `0` とする。時間・領域ともに $O(1)$
- `PersistentLazySegmentTree<M> seg(values, node_count = 0)`
  配列からバージョン `0` を作る。`node_count` を指定すると、初期構築分を含めて集約値のノードを事前確保する。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void reserve(size_t node_count)`
  集約値のノードを `node_count` 個分以上事前確保する。再確保が必要なら $O(P)$、それ以外は $O(1)$
- `int set(k, x)` / `int set(t, k, x)`
  バージョン `t` の位置 `k` に `x` を代入した新しいバージョンを作り、その番号を返す。償却 $O(\log N)$
- `int apply(l, r, op)` / `int apply(t, l, r, op)`
  バージョン `t` の区間 `[l, r)` に作用素 `op` を適用した新しいバージョンを作り、その番号を返す。償却 $O(\log N)$
- `int copy_range(src, l, r)` / `int copy_range(dst, src, l, r)`
  バージョン `dst` の区間 `[l, r)` を、バージョン `src` の同じ区間の値で置き換えた新しいバージョンを作り、その番号を返す。償却 $O(\log N)$
- `T query(l, r) const` / `T query(t, l, r) const`
  バージョン `t` の区間 `[l, r)` を左から順に集約する。空区間では単位元を返す。$O(\log N)$
- `T all_query() const` / `T all_query(t) const`
  配列全体の集約値を返す。$O(1)$
- `T get(k) const` / `T get(t, k) const`
  位置 `k` の値を返す。配列長が $0$ なら単位元を返す。$O(\log N)$
- `int search_right(l, cond) const` / `int search_right(t, l, cond) const`
  `cond(query(t, l, r))` を満たす最大の `r` を返す。末尾まで成立すれば `n`。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int search_left(r, cond) const` / `int search_left(t, r, cond) const`
  `cond(query(t, l, r))` を満たす最小の `l` を返す。先頭まで成立すれば `0`。`cond` の判定を除き $O(\log N)$（`cond` の呼び出しは $O(\log N)$ 回）
- `int versions() const` / `int latest_version() const`
  バージョン数 / 最新のバージョン番号を返す。$O(1)$

## 使い方
`M` には遅延セグメント木と同じ演算を定義する。`T` と `L` はコピーと代入ができる型とする。

- `T` / `L`：集約値 / 作用素の型
- `f(a, b)` / `e()`：集約値の結合 / 単位元
- `g(value, op)`：集約値に作用素を適用する
- `h(a, b)` / `l()`：作用素 `a` の後に `b` を適用する合成 / 恒等作用素

`f` と `h` は結合的で、作用は `g(f(a, b), op) == f(g(a, op), g(b, op))` を満たすものとする。
非可換な集約・作用も使える。区間和なら `T` に和と要素数を持たせる。
バージョン番号は作成済みのもの、区間は `0 <= l <= r <= N` とする。
要素数、バージョン数、集約値のノード数、保存する遅延作用の個数は、それぞれ `int` に収まる必要がある。
空区間への更新・コピーや同じバージョンからのコピーも、新しいバージョン番号を返す。

境界探索に渡す述語は `cond(M::e()) == true` を満たし、区間を伸ばす方向で `true` から `false` への変化が高々1回であるものを使う。

区間加算・区間和では各要素に長さ1を持たせた配列から構築する。サイズ指定で使われる単位元 `{0, 0}` は長さ0を表す。

```cpp
struct Monoid {
    struct T { long long sum; int len; };
    using L = long long;
    static T f(T a, T b) { return {a.sum + b.sum, a.len + b.len}; }
    static T g(T a, L x) { return {a.sum + x * a.len, a.len}; }
    static L h(L a, L b) { return a + b; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
};

vector<Monoid::T> values{ {2, 1}, {3, 1}, {5, 1} };
PersistentLazySegmentTree<Monoid> seg(values);
int a = seg.apply(0, 2, 4);
seg.copy_range(0, 1, 2);
long long sum = seg.all_query().sum; // 14
long long old = seg.get(a, 1).sum;   // 7
```

$N \ge 2$ の配列から構築し、代入・区間更新・コピーを合わせて $Q$ 回行う場合、集約値のノードは最大 $2N - 1 + 2Q\lceil\log_2 N\rceil$ 個になる。
この上限を `node_count` や `reserve` に渡すと集約値のノードの再確保を避けられる。
遅延作用や区間の境界を保存する領域は別に確保する。上限を超える事前確保をしなければ、全体の使用領域は $O(N + Q \log N)$。

## 実装上の補足
更新した経路だけをコピーし、ほかの部分木はバージョン間で共有する。
部分木全体にかかる作用は合成し、適用前のノード番号と組にして `Pending` に保存する。
`root` と子の番号には `Pending` を指す負の値もあるため、集約値の取得には `query` や `all_query` を使う。

初期配列の一部を境界で二つに分けて別々の作用を施す場合は、境界の位置と両側の作用をまとめて保存できる。
後からこの区間の一部を更新するときに、必要な深さまで子を作る。
区間積の取得や境界探索では子を作らず、保存した作用を初期配列の区間積に適用する。
