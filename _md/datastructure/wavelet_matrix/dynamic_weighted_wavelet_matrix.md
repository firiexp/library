---
title: 動的重み付きWavelet Matrix(Dynamic Weighted Wavelet Matrix)
documentation_of: //datastructure/wavelet_matrix/dynamic_weighted_wavelet_matrix.cpp
---

## 説明
固定長配列の値と重みを更新しながら、位置と値の両方が指定範囲に入る要素の個数と重み和を求める。

## できること
$N$ は配列長、$M$ は初期値を含む候補の登録数、$\sigma$ は候補値の種類数とする。
各位置で候補値が一つに限られる場合を「値固定」と呼ぶ。

- `DynamicWeightedWaveletMatrix<T, U> wm(n)`
  長さ `n` の構築前オブジェクトを作る。$O(1)$
- `DynamicWeightedWaveletMatrix<T, U> wm(v, w)`
  値を `v` に固定し、`w` を初期重みとして構築する。$O(N \log N)$
- `DynamicWeightedWaveletMatrix<T, U> wm(v, w, vector<pair<int, T>> candidates)`
  初期値 `v` と初期重み `w` で構築する。`candidates` の `(位置, 値)` を更新候補に加える。$O(M \log M)$
- `void init(int size)`
  値・重み・登録候補を消去し、長さ `size` の構築前の状態に戻す。初回は $O(1)$、再初期化時は既存要素の破棄に線形
- `void reserve_candidates(int capacity)`
  初期化後、`build` の前に追加候補 `capacity` 件分の領域を予約する。再確保時は登録済みの追加候補数に対して線形、それ以外は $O(1)$
- `add_value_candidate(k, x)`
  位置 `k` に代入する可能性がある値 `x` を登録する。構築後には呼べない。償却 $O(1)$
- `build(v, w)`
  初期値 `v` を候補に加え、初期重み `w` で構築する。時間 $O(M \log M)$、領域 $O(M \log \sigma)$
- `bool set_value(k, x)`
  位置 `k` の値を `x` に変更する。登録候補になければ変更せず `false`。$O(\log \sigma \log M)$
- `set_weight(k, w)`
  位置 `k` の重みを `w` に変更する。$O(\log \sigma \log M)$
- `add_weight(k, delta)`
  位置 `k` の重みに `delta` を加算する。$O(\log \sigma \log M)$
- `bool set(k, x, w)`
  位置 `k` の値と重みを変更する。`x` が登録候補になければ変更せず `false`。$O(\log \sigma \log M)$
- `get_value(k)`
  位置 `k` の現在の値を返す。$O(1)$
- `get_weight(k)`
  位置 `k` の現在の重みを返す。$O(1)$
- `range_cursor(l, r)`
  区間 $[l, r)$ に対応する二分木の根を `Cursor` として返す。$O(\log N)$
- `split(cur)`
  葉でない `Cursor` を値の小さい子 `low` と大きい子 `high` に分ける。$O(\log M)$
- `Cursor::is_leaf()`
  葉なら `true`。$O(1)$
- `Cursor::empty()`
  含まれる要素がなければ `true`。$O(1)$
- `Cursor::count()`
  含まれる要素数を返す。$O(1)$
- `Cursor::sum()`
  含まれる要素の重み和を返す。$O(1)$
- `Cursor::info()`
  要素数と重み和を `CountSum` として返す。$O(1)$
- `Cursor::value()`
  空でない葉の値を返す。$O(1)$
- `CountSum count_sum_less_index(int l, int r, int xi) const`
  区間 $[l, r)$ で値の圧縮添字が `xi` 未満の要素数と重み和を返す。$O(\log \sigma \log M)$
- `count_sum_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の要素数と重み和を返す。$O(\log \sigma \log M)$
- `count_sum_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の要素数と重み和を返す。$O(\log \sigma \log M)$
- `count_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の要素数を返す。$O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$
- `count_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の要素数を返す。$O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$
- `sum_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の重み和を返す。$O(\log \sigma \log M)$
- `sum_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の重み和を返す。$O(\log \sigma \log M)$
- `bool prev_value(l, r, upper, res)`
  区間 $[l,r)$ にある `upper` 未満の最大値を `res` に返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$
- `bool next_value(l, r, lower, res)`
  区間 $[l,r)$ にある `lower` 以上の最小値を `res` に返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$
- `T kth_smallest(l, r, k) const`
  区間 $[l, r)$ の小さい方から 0-indexed で `k` 番目の値を返す。`0 <= k < r - l`。時間 $O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$。追加領域 $O(1)$
- `T kth_largest(l, r, k) const`
  区間 $[l, r)$ の大きい方から 0-indexed で `k` 番目の値を返す。`0 <= k < r - l`。時間 $O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$。追加領域 $O(1)$
- `sum_k_smallest(l, r, k)`
  区間 $[l, r)$ の小さい方から `k` 個の重み和を返す。`0 <= k <= r - l` とし、同値なら位置が小さい順に扱う。$O(\log \sigma \log M)$
- `count_sum_equal(l, r, x)`
  区間 $[l, r)$ にある値 `x` の個数と重み和を返す。$O(\log \sigma + \log M)$
- `freq(l, r, x)`
  区間 $[l, r)$ にある値 `x` の個数を返す。$O(\log \sigma + \log M)$、値固定時は $O(\log \sigma)$
- `sum_equal(l, r, x)`
  区間 $[l, r)$ にある値 `x` の重み和を返す。$O(\log \sigma + \log M)$
- `range_count_sum(l, r, lower, upper)`
  位置が区間 $[l, r)$ にあり、値が $lower \leq a_i < upper$ を満たす要素数と重み和を返す。$O(\log \sigma \log M)$
- `range_freq(l, r, lower, upper)`
  位置が区間 $[l, r)$ にあり、値が $lower \leq a_i < upper$ を満たす要素数を返す。$O(\log \sigma \log M)$、値固定時は $O(\log \sigma)$
- `range_sum(l, r, lower, upper)`
  位置が区間 $[l, r)$ にあり、値が $lower \leq a_i < upper$ を満たす重み和を返す。$O(\log \sigma \log M)$

## 使い方
要素数と重み和を返す `CountSum` は、個数 `count` と重み和 `sum` を持つ。
`T` は値の型、`U` は重みとその総和の型とする。`U()` が加算の単位元となり、加減算できる型を使う。集計途中の和も `U` で表せる必要がある。
入力を先読みし、値変更で現れる `(位置, 値)` を `add_value_candidate` で登録してから `build` する。
クエリにだけ現れる境界値は登録不要。

```cpp
DynamicWeightedWaveletMatrix<int, long long> wm(n);
for (auto [k, x] : updates) wm.add_value_candidate(k, x);
wm.build(values, weights);
```

`Cursor` を使うと、必要な側だけへ値の二分木を降りられる。

```cpp
auto cur = wm.range_cursor(l, r);
assert(!cur.empty());
while (!cur.is_leaf()) {
    auto children = wm.split(cur);
    cur = children.high.empty() ? children.low : children.high;
}
auto maximum = cur.value();
```

更新を行うと、それ以前に作った `Cursor` は無効になる。

## 実装上の補足
各位置の候補を連続したスロットに並べ、現在の値に対応するスロットだけを有効にする。
値を変更すると、元のスロットが無効になり、新しいスロットが有効になる。

- 値を変更できる場合、各段で64スロットずつをまとめ、有効なスロットの個数を Fenwick 木で管理する。区間の両端で64個に満たない部分はビット列から数える。
- 各段の重み和を管理する Fenwick 木は、その段で集計する区間の最大長に合わせて分割する。区間和を求めるときは、左右の端点からたどる経路が合流したところで走査を止める。
- `is_integral_v<U>` が真で初期重みがすべてゼロなら、各段の重み和を記録する配列を256要素単位で更新時に確保する。配列全体が256要素に満たない場合は構築時に確保する。
- `kth_smallest` と `kth_largest` は同じ値が複数あればその個数分を数える。重みは順位に影響しない。
