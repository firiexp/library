---
title: 区間更新・区間コピー付き永続セグメント木
documentation_of: //datastructure/segmenttree/persistent_lazy_segtree.cpp
---

## 説明
過去のバージョンから区間更新した列や、別のバージョンの区間をコピーした列を作る。
更新前の列を保持し、任意のバージョンの区間積を求められる。

## できること
要素数を $N$、モノイドの各演算と述語の判定を $O(1)$ とする。
バージョン番号 `t` を省くと最新のバージョンを使う。`copy_range` で省けるのはコピー先の `dst`。

- `PersistentLazySegmentTree<M> seg(n)`
  各要素が `M::e()` の長さ `n` の配列をバージョン0とする。時間・領域ともに $O(1)$
- `PersistentLazySegmentTree<M> seg(values)`
  配列を初期バージョン `0` として構築する。時間・領域ともに $O(N)$
- `int update(l, r, op)` / `int update(t, l, r, op)`
  バージョン `t` の区間 `[l, r)` に作用素 `op` を適用した新しいバージョンを作り、その番号を返す。償却 $O(\log N)$
- `int copy_range(src, l, r)` / `int copy_range(dst, src, l, r)`
  バージョン `dst` の区間 `[l, r)` を、バージョン `src` の同じ区間の値で置き換えた新しいバージョンを作り、その番号を返す。償却 $O(\log N)$
- `T query(l, r) const` / `T query(t, l, r) const`
  バージョン `t` の区間 `[l, r)` を左から順に集約する。空区間では単位元を返す。$O(\log N)$
- `T all_query() const` / `T all_query(t) const`
  配列全体の集約値を返す。$O(1)$
- `T get(k) const` / `T get(t, k) const`
  位置 `k` の値を返す。$O(\log N)$
- `int search_right(l, cond) const` / `int search_right(t, l, cond) const`
  `cond(query(t, l, r))` を満たす最大の `r` を返す。末尾まで成立すれば `n`。$O(\log N)$
- `int search_left(r, cond) const` / `int search_left(t, r, cond) const`
  `cond(query(t, l, r))` を満たす最小の `l` を返す。先頭まで成立すれば `0`。$O(\log N)$
- `int versions() const` / `int latest_version() const`
  バージョン数 / 最新のバージョン番号を返す。$O(1)$

## 使い方
`M` には遅延セグメント木と同じ演算を定義する。

- `T` / `L`：集約値 / 作用素の型
- `f(a, b)` / `e()`：集約値の結合 / 単位元
- `g(value, op)`：集約値に作用素を適用する
- `h(a, b)` / `l()`：作用素 `a` の後に `b` を適用する合成 / 恒等作用素

`f` と `h` は結合的で、作用は `g(f(a, b), op) == f(g(a, op), g(b, op))` を満たすものとする。
非可換な集約・作用も使える。区間和なら `T` に和と要素数を持たせる。
バージョン番号は作成済みのもの、区間は `0 <= l <= r <= N` とする。
空区間への更新・コピーや同じバージョンからのコピーも、新しいバージョン番号を返す。

境界探索に渡す述語は `cond(M::e()) == true` を満たし、区間を伸ばす方向で `true` から `false` への変化が高々1回であるものを使う。
負の要素を含む和では、上限との比較は一般にこの条件を満たさない。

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
int a = seg.update(0, 2, 4);
seg.copy_range(0, 1, 2);
long long sum = seg.all_query().sum; // 14
long long old = seg.get(a, 1).sum;   // 7
```

## 実装上の補足
更新・コピーの追加ノード数は $O(\log N)$。
各操作の再帰に $O(\log N)$ の作業領域を使う。

変更が必要なノードだけを複製し、残りは過去のバージョンと共有する。
コピー元と先のノードが同じで、祖先から引き継ぐ作用が双方になければ、その部分木をそのまま共有する。
子が変わらず、作用の適用も不要な親は作り直さない。値や作用素の等値比較は要求しない。
クエリでは遅延作用を引数で引き継ぐ。
境界探索も同様に、条件を満たす部分木を飛ばし、最初に満たさない部分木へ降下する。集約の左右の順序を保ち、遅延伝播やノードの複製は行わない。
