---
title: Implicit Treap
documentation_of: //datastructure/ordered_set/implicit_treap.cpp
---

## 説明
列の途中で要素を挿入・削除しながら区間を更新・集約できる。

## できること
`M` は集約と区間更新を定義する型で、`T` は要素と集約値、`L` は作用素の型とする。
列の要素数を $N$ とし、`M` の各演算と述語の判定を $O(1)$ とする。

- `ImplicitTreap<M> tr`
  空列を作る。$O(1)$
- `ImplicitTreap<M> tr(v)`
  配列 `v` から列を作る。$O(N)$
- `int size()`
  要素数を返す。$O(1)$
- `bool empty()`
  空列なら `true`。$O(1)$
- `void reserve(int capacity)`
  要素数の見込みを指定し、ノード用の領域を確保する。再確保には確保済みノード数に比例する時間がかかる。
- `T all_fold()`
  列全体の集約値を返す。空なら `M::e()`。$O(1)$
- `void insert(int k, T x)`
  `x` を位置 `k` の前に挿入する。期待償却 $O(\log N)$
- `void push_front(T x)`, `void push_back(T x)`
  先頭または末尾に挿入する。期待償却 $O(\log N)$
- `T erase(int k)`
  位置 `k` の要素を削除して返す。期待償却 $O(\log N)$
- `T pop_front()`, `T pop_back()`
  先頭または末尾を削除して返す。期待償却 $O(\log N)$
- `T get(int k)`
  位置 `k` の要素を返す。期待 $O(\log N)$
- `vector<T> to_vector()`
  現在の列順に全要素を返す。反転・遅延作用を反映するが、列の内容は保つ。$O(N)$
- `void set(int k, T x)`
  位置 `k` の要素を `x` に置き換える。期待 $O(\log N)$
- `void apply(int l, int r, L x)`
  半開区間 $[l, r)$ に作用素 `x` を適用する。列全体なら $O(1)$、それ以外は期待 $O(\log N)$
- `void reverse(int l, int r)`
  半開区間 $[l, r)$ を反転する。列全体なら $O(1)$、それ以外は期待償却 $O(\log N)$
- `void move_range(int l, int r, int k)`
  半開区間 $[l, r)$ を切り取り、残りの列の位置 `k` の前へ移す。期待償却 $O(\log N)$
- `T fold(int l, int r)`
  半開区間 $[l, r)$ の順序付き集約を返す。期待 $O(\log N)$
- `pair<T, T> fold_both(int l, int r)`
  半開区間 $[l, r)$ の集約値を `{左から右, 右から左}` で返す。期待 $O(\log N)$
- `int search_right(int l, F cond)`
  `cond(fold(l, r))` を満たす最大の `r` を返す。末尾まで成立すれば `size()`、1要素も含められなければ `l`。期待 $O(\log N)$
- `int search_left(int r, F cond)`
  `cond(fold(l, r))` を満たす最小の `l` を返す。先頭まで成立すれば `0`、1要素も含められなければ `r`。期待 $O(\log N)$

## 使い方
位置は 0-indexed、区間は `0 <= l <= r <= size()` を満たす半開区間とする。
`move_range(l, r, k)` の移動先は切り取り後の列を基準とし、`0 <= k <= size() - (r - l)` とする。
例えば `[a,b,c,d,e]` に `move_range(1, 3, 2)` を行うと、残りの `[a,d,e]` の位置2へ `[b,c]` を挿入して `[a,d,b,c,e]` になる。

区間加算・区間和なら、`M` を次のように定義する。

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

ImplicitTreap<Monoid, true> tr;
tr.push_back({3, 1});
tr.push_back({7, 1});
tr.apply(0, 1, 2);
tr.reverse(0, 2);
auto values = tr.to_vector();  // [{7, 1}, {5, 1}]
auto total = tr.fold(0, 2);    // {12, 2}
```

既定の `ImplicitTreap<M>` は非可換モノイドでも `reverse` 後の列の順に `fold` を計算する。
`M::f` が可換なら、`ImplicitTreap<M, true>` で連続する要素を葉にまとめ、集約値を片方向分だけ持つ。

`apply` を使うには、任意の集約値 $a,b$ と作用素 $x$ について `M::f` と `M::g` が次の等式を満たす必要がある。

$$
g(f(a, b), x) = f(g(a, x), g(b, x))
$$

作用素は `h(古い作用, 新しい作用)` の順に合成する。更新に区間の長さが必要なら、上の例のように `T` に長さを持たせる。

境界探索の `cond` は `M::e()` で `true` とし、区間を伸ばすと `true` から `false` への変化が高々1回になるものを使う。
左右とも集約の順序は列の左から右であり、非可換モノイドでも使える。

```cpp
int right = tr.search_right(l, [&](const auto &x) { return x.sum <= limit; });
int left = tr.search_left(r, [&](const auto &x) { return x.sum <= limit; });
```

この例では、`T` が和 `sum` を持ち、各要素と `limit` は非負とする。

## 実装上の補足
各分岐点に左部分木の要素数を持つ。
反転では区間の両端を同時にたどり、左右の部分木で区間に含まれる部分を反転して入れ替える。

`ImplicitTreap<M, true>` では各要素を確率 $1/32$ で分岐点に選ぶ。
選ばなかった要素は、列の中で連続する範囲ごとに1つの葉にまとめる。
優先度と独立に操作を選ぶとき、指定した位置を含む葉の要素数の期待値は $O(1)$。
反転や移動でも葉が分かれるため、ノード用の配列を再確保することがある。

配列から木を作るときは、右の子を指す欄をスタックに使う。木を格納する配列を除くと、構築時の作業領域は $O(1)$。
削除したノードは再利用する。
これまでの要素数と `reserve` に渡した値のうち、最も大きい値を $H$ とする。木の保持には $O(H)$ の領域を使う。
`to_vector` は遅延作用を伝播しながら巡回するため非 `const` である。
各操作の再帰深さは期待 $O(\log N)$、偏った木では最悪 $O(N)$。
